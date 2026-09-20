"""Run portable C++/Python/Node regression tests without hardware or pyserial."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "webApp"))
from telemetry import format_frame, process_readings
from test_moving_line import readings_at


def run(command, **kwargs):
    return subprocess.run([str(part) for part in command], cwd=ROOT, check=True, **kwargs)


def main():
    compiler = shutil.which(os.environ.get("CXX", "g++"))
    node = shutil.which("node")
    if not compiler or not node:
        raise SystemExit("Install a C++11 compiler (g++, or set CXX) and Node.js, then retry.")
    build = ROOT / "tests" / ".build"
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        temp = Path(tmp)
        exe = temp / ("control_test.exe" if os.name == "nt" else "control_test")
        flags = ["-std=c++11", "-Wall", "-Wextra", "-Werror", "-I.", "-Itests/stubs"]
        run([compiler, *flags, "tests/control_test.cpp", "RobotController.cpp",
             "PIDController.cpp", "Motor.cpp", "-o", exe])
        run([exe])
        # Smoke compilation against host stubs is not a target-board build.
        run([compiler, *flags, "-c", "main.cpp", "-o", temp / "main.o"])
        fixtures = json.loads((ROOT / "tests/fixtures/telemetry.json").read_text())
        generated = []
        for case in fixtures:
            readings, position, detected = process_readings(case["raw"])
            assert readings == case["sensors"], case["name"]
            assert abs(position - case["position"]) < 0.001, case["name"]
            assert detected == case["detected"], case["name"]
            firmware = run([exe, "--frame", *case["raw"]], capture_output=True, text=True).stdout
            assert firmware == format_frame(case["raw"]), (case["name"], firmware)
            generated.append({**case, "frame": firmware})
        assert process_readings(readings_at(-10))[2] is False
        assert process_readings(readings_at(25))[1] == 2.5
        assert process_readings(readings_at(60))[2] is False
        generated_path = temp / "frames.json"
        generated_path.write_text(json.dumps(generated), encoding="utf-8")
        run([node, "--test", "tests/web.test.cjs"], env={**os.environ, "TELEMETRY_FIXTURES": str(generated_path)})
        for source in (ROOT / "webApp/js").glob("*.js"):
            run([node, "--check", source])
        # Syntax-check tools without importing optional serial/plotting dependencies.
        for source in [ROOT / "read_raw_serial.py", ROOT / "stm32_plotter.py",
                       *ROOT.glob("webApp/*.py")]:
            compile(source.read_text(encoding="utf-8"), str(source), "exec")
        print("PASS shared C++/Python/JavaScript fixtures and all source syntax checks")


if __name__ == "__main__":
    main()
