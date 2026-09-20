#include "RobotController.hpp"
#include "Motor.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <limits>

static void near(float actual, float expected) {
    assert(std::fabs(actual - expected) < 0.001f);
}
static void bounded(MotorCommand command) {
    assert(std::isfinite(command.left) && std::isfinite(command.right));
    assert(std::fabs(command.left) <= 100 && std::fabs(command.right) <= 100);
}
static void stopped(MotorCommand command) {
    near(command.left, 0);
    near(command.right, 0);
    assert(!command.enabled);
}
static LineReading centered() {
    const float raw[6] = {0, 0, 1, 0.4f, 0, 0};
    return readLine(raw);
}
static MotorCommand next(RobotController& robot, int left = 0, int right = 0) {
    return robot.update(0.03f, 0, centered(), left, right, true);
}

int main(int argc, char** argv) {
    if (argc == 8 && std::strcmp(argv[1], "--frame") == 0) {
        float raw[6];
        for (int i = 0; i < 6; ++i) raw[i] = std::strtof(argv[i + 2], 0);
        char buffer[128];
        const int size = formatTelemetry(buffer, sizeof(buffer), readLine(raw));
        assert(size > 0 && static_cast<unsigned>(size) < sizeof(buffer));
        std::printf("%s", buffer);
        return 0;
    }
    DigitalOut mode, direction;
    PwmOut pwm;
    Motor motor(mode, direction, pwm, Unipolar);
    motor.setSignedSpeed(-30);
    near(motor.getSpeed(), 30);
    assert(!motor.getDirection() && direction.value == 1);
    near(pwm.duty, 0.7f);
    motor.setSignedSpeed(130);
    near(motor.getSpeed(), 100);
    assert(motor.getDirection() && direction.value == 0);
    motor.setSignedSpeed(0);
    near(pwm.duty, 1);
    motor.setSignedSpeed(std::numeric_limits<float>::quiet_NaN());
    near(motor.getSpeed(), 0);
    motor.setSpeed(-30); // Magnitude-only legacy API remains unchanged.
    near(motor.getSpeed(), 0);
    std::puts("PASS motor direction, magnitude, clamp and invalid input");

    PIDController pid(0.08f, 0.04f, 0.004f);
    for (int i = 0; i < 10000; ++i) {
        const float command = pid.compute(0, 600, 0.03f);
        assert(command >= 0 && command <= 100);
    }
    near(pid.compute(600, 0, 0.03f), 0);
    pid.reset();
    near(pid.compute(0, 60, 0.03f), 4.872f); // No derivative kick after reset.
    near(pid.compute(0, 60, 0), 0);
    near(pid.compute(0, 60, -1), 0);
    near(pid.compute(0, 60, std::numeric_limits<float>::quiet_NaN()), 0);
    pid.setOutputLimits(0, 10);
    for (int i = 0; i < 1000; ++i) assert(pid.compute(0, 600, .03f) <= 10);
    std::puts("PASS PID saturation recovery, reset, dt and dynamic limits");

    RobotController manual;
    for (int i = 0; i < 10000; ++i)
        bounded(manual.update(.03f, 1, centered(), 0, 0));
    stopped(manual.update(.03f, 0, centered(), 0, 0));
    // Repeating startup demand must not inherit the previous saturation.
    RobotController fresh;
    near(manual.update(.03f, .1f, centered(), 0, 0).left,
         fresh.update(.03f, .1f, centered(), 0, 0).left);
    std::puts("PASS stalled manual command stops immediately at zero target");

    RobotController robot;
    next(robot); // follow
    assert(robot.state() == STATE2);
    stopped(next(robot)); // sensor testing
    assert(robot.state() == STATE3);
    MotorCommand turn = next(robot, 9000, -9000);
    assert(robot.state() == STATE4 && turn.enabled);
    near(turn.left, 30); near(turn.right, -30);
    // Previous-state counts did not cause instant rotation completion.
    turn = robot.update(.03f, 0, centered(), 1280, -1280);
    stopped(turn);
    // Settle is nonblocking: a button can leave it immediately.
    stopped(next(robot));
    assert(robot.state() == STATE1);
    next(robot); next(robot);
    turn = next(robot);
    assert(turn.enabled);
    robot.update(.03f, 0, centered(), 1280, -1280);
    for (int i = 0; i < 17; ++i) stopped(robot.update(.03f, 0, centered(), 0, 0));
    assert(robot.state() == STATE2);
    assert(robot.update(.03f, 0, centered(), 0, 0).enabled);
    std::puts("PASS state cycle, rotation entry, settle interrupt and completion");

    RobotController bluetooth;
    next(bluetooth);
    turn = bluetooth.update(.03f, 0, centered(), 0, 0, false, true);
    assert(bluetooth.state() == STATE4 && turn.enabled);
    // One moving wheel must not mask a stalled wheel.
    for (int i = 0; i < 340; ++i) bluetooth.update(.03f, 0, centered(), 100, 0);
    assert(bluetooth.state() == STATE3 && bluetooth.rotationFault());
    stopped(bluetooth.update(.03f, 0, centered(), 0, 0));
    turn = next(bluetooth);
    assert(turn.enabled && !bluetooth.rotationFault());
    std::puts("PASS Bluetooth rotation, single-wheel stall timeout and retry");

    RobotController follower;
    next(follower);
    const float edgeRaw[6] = {0, 0, 0, 0, 0, 1};
    const float lostRaw[6] = {0, 0, 0, 0, 0, 0};
    bounded(follower.update(.03f, 0, readLine(edgeRaw), 0, 0));
    const MotorCommand loss = follower.update(.03f, 0, readLine(lostRaw), 0, 0);
    near(loss.left, loss.right); // No spurious steering on loss.
    for (int i = 0; i < 30; ++i) follower.update(.03f, 0, readLine(lostRaw), 0, 0);
    stopped(follower.update(.03f, 0, readLine(lostRaw), 0, 0));
    const MotorCommand found = follower.update(.03f, 0, centered(), 0, 0);
    assert(found.enabled); near(found.left, found.right);
    std::puts("PASS loss decay, explicit stop, no steering kick and reacquisition");

    RobotController fast, slow;
    fast.update(.03f, .1f, centered(), 30, 30);
    fast.update(.03f, .1f, centered(), 30, 30);
    slow.update(.06f, .1f, centered(), 60, 60);
    near(fast.measuredRpm(), slow.measuredRpm());
    assert(pulseDelta(20, 10) == 10);
    assert(pulseDelta(-20, -10) == -10);
    assert(pulseDelta(INT32_MIN, INT32_MAX) == 1);
    assert(pulseDelta(INT32_MAX, INT32_MIN) == -1);
    stopped(fast.update(0, 1, centered(), 0, 0));
    assert(fast.state() == STATE3);
    std::puts("PASS measured sample time, cumulative counts and wraparound");
}
