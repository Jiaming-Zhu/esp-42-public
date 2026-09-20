const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const { ReadableStream } = require('node:stream/web');
const fixtures = JSON.parse(fs.readFileSync(process.env.TELEMETRY_FIXTURES, 'utf8'));

function setup() {
    const rectangles = [];
    const drawContext = new Proxy({}, {
        get(target, key) {
            if (key in target) return target[key];
            if (key === 'fillRect') return (x, y, w, h) => {
                if (target.fillStyle === '#FFF') rectangles.push({ x, y, w, h });
            };
            return () => {};
        },
        set(target, key, value) { target[key] = value; return true; }
    });
    const elements = new Map();
    function element(id) {
        if (!elements.has(id)) elements.set(id, {
            value: id === 'baud-rate' ? '115200' : '',
            textContent: '', disabled: id === 'port-selector', listeners: {},
            classList: { toggle() {} },
            addEventListener(name, handler) { this.listeners[name] = handler; },
            appendChild() {}, replaceChildren() {},
            getContext() { return drawContext; }, width: 800, height: 600
        });
        return elements.get(id);
    }
    const window = { addEventListener() {}, i18n: {translate: key => key} };
    const document = {getElementById: element, addEventListener() {}, createElement: () => ({})};
    const context = vm.createContext({
        console, TextDecoder, window, document,
        navigator: { serial: {} }, alert() {}
    });
    for (const file of ['serial.js', 'visualization.js']) {
        vm.runInContext(fs.readFileSync('webApp/js/' + file, 'utf8'), context);
    }
    vm.runInContext('globalThis.serial = serialCommunication; globalThis.Serial = SerialCommunication; globalThis.Visual = SensorVisualization;', context);
    return { context, serial: context.serial, rectangles, element };
}

test('C++ telemetry survives every possible serial chunk boundary', () => {
    for (const fixture of fixtures) {
        for (let split = 0; split < fixture.frame.length; split++) {
            const { serial } = setup();
            const frames = [];
            serial.onDataReceived = data => frames.push(data);
            serial.processData(fixture.frame.slice(0, split));
            assert.equal(frames.length, 0);
            serial.processData(fixture.frame.slice(split));
            assert.equal(frames.length, 1);
            assert.deepEqual(Array.from(frames[0].sensors), fixture.sensors);
            assert.equal(frames[0].linePosition, fixture.position);
            assert.equal(frames[0].lineDetected, fixture.detected);
        }
    }
});

test('logs, partial/duplicate fields, NaN, ranges and inconsistent detection are rejected', () => {
    const { serial } = setup();
    let callbacks = 0;
    serial.onDataReceived = () => callbacks++;
    const valid = fixtures[1].frame.trim();
    const invalid = [
        'T1:60 C1:50.00', '###Line Detected### target:060 current:050',
        '0:1.00 Line:0', valid.replace('Detected:1', ''),
        valid + ' 0:0', valid.replace('Line:2.50', 'Line:NaN'),
        valid.replace('Line:2.50', 'Line:-1'), valid.replace('Line:2.50', 'Line:6'),
        valid.replace('0:0.00', '0:1.10'), valid.replace('2:1.00', '2:1junk'),
        valid.replace('Detected:1', 'Detected:0'), valid.replace('Detected:1', 'Detected:2')
    ];
    for (const line of invalid) assert.equal(serial.parseLine(line), false, line);
    assert.equal(callbacks, 0);
    assert.equal(serial.parseLine(valid.replaceAll(' ', '\t')), true);
    assert.equal(callbacks, 1);
});

test('overlong input is bounded and recovery starts at the next full line', () => {
    const { serial } = setup();
    let callbacks = 0;
    serial.onDataReceived = () => callbacks++;
    serial.processData('x'.repeat(100000));
    assert.ok(serial.buffer.length <= serial.maxLineLength);
    serial.processData(fixtures[0].frame); // This is the discarded tail.
    assert.equal(callbacks, 0);
    serial.processData(fixtures[0].frame + fixtures[1].frame.replace('\n', '\r\n'));
    assert.equal(callbacks, 2);
});

test('left, center and right draw at the correct sensor centers; loss hides line', () => {
    const { context, rectangles } = setup();
    const visual = new context.Visual('sensor-canvas');
    assert.equal(rectangles.length, 0);
    for (const sensor of visual.sensorPositions) {
        assert.ok(sensor.y + sensor.height + 15 < visual.dividerY);
    }
    for (const fixture of fixtures.slice(0, 3)) {
        rectangles.length = 0;
        visual.updateData({sensors:fixture.sensors, linePosition:fixture.position, lineDetected:true});
        const rect = rectangles.at(-1);
        const expectedX = 400 + (fixture.position - 2.5) * 10 * visual.scaleFactor;
        assert.ok(Math.abs(rect.x + rect.w / 2 - expectedX) < 0.001);
    }
    rectangles.length = 0;
    visual.updateData({sensors:[0,0,0,0,0,0], linePosition:2.5, lineDetected:false});
    assert.equal(rectangles.length, 0);
    visual.clearData();
    assert.equal(visual.lineDetected, null);
});

function mockPort() {
    let streamController;
    const port = {
        opened: false, closed: 0,
        async open() {
            this.opened = true;
            this.readable = new ReadableStream({ start(controller) { streamController = controller; } });
        },
        async close() {
            assert.equal(this.readable.locked, false, 'release the reader before closing');
            this.closed++;
            this.opened = false;
        },
        fail() { streamController.error(new Error('unplugged')); }
    };
    return port;
}

test('disconnect releases stream lock and supports reconnect without stale bytes', async () => {
    const { serial } = setup();
    const states = [];
    serial.onConnectionChange = value => states.push(value);
    const port = mockPort();
    await serial.connect(port, 115200);
    serial.processData('0:0.');
    await serial.disconnect();
    assert.equal(port.closed, 1);
    assert.equal(serial.port, null);
    assert.equal(serial.buffer, '');
    await serial.connect(port, 115200);
    await serial.disconnect();
    assert.deepEqual(states, [true, false, true, false]);
});

test('unplug/read failure clears connection state and permits reconnect', async () => {
    const { serial } = setup();
    let errors = 0;
    serial.onError = () => errors++;
    const port = mockPort();
    await serial.connect(port, 115200);
    port.fail();
    await serial.readTask;
    assert.equal(errors, 1);
    assert.equal(serial.readingData, false);
    assert.equal(serial.port, null);
    await serial.connect(port, 115200);
    await serial.disconnect();
});

test('duplicate connection attempts and rejected opens do not corrupt the active port', async () => {
    const { serial } = setup();
    const port = mockPort();
    await serial.connect(port, 115200);
    await assert.rejects(() => serial.connect(mockPort(), 115200));
    assert.equal(serial.port, port);
    await serial.disconnect();
    await assert.rejects(() => serial.connect({open:async () => {throw new Error('busy');}}, 115200));
    assert.equal(serial.connecting, false);
    assert.equal(serial.port, null);
});

test('UI uses the selected saved port and restores controls after disconnection', async () => {
    const { context, serial, element } = setup();
    const port = mockPort();
    let requested = 0;
    context.navigator.serial.getPorts = async () => [port];
    context.navigator.serial.requestPort = async () => { requested++; return mockPort(); };
    vm.runInContext(fs.readFileSync('webApp/js/app.js', 'utf8'), context);
    vm.runInContext('initApp()', context);
    assert.equal(element('port-selector').disabled, false);
    await vm.runInContext('refreshPorts()', context);
    element('port-selector').value = '0';
    await vm.runInContext('connectToPort()', context);
    assert.equal(serial.port, port);
    assert.equal(requested, 0);
    assert.equal(element('connect-button').disabled, true);
    await serial.disconnect();
    assert.equal(element('connect-button').disabled, false);
    assert.ok(element('line-position').textContent.endsWith('--'));
});

test('demo derives the center from sensors and supports explicit line loss', () => {
    const { context, element } = setup();
    vm.runInContext('sensorVisualization = new SensorVisualization("sensor-canvas");', context);
    vm.runInContext(fs.readFileSync('webApp/js/demo.js', 'utf8'), context);
    for (let i = 0; i < 6; i++) element('sensor-' + i).value = [0,0,1,1,0,0][i];
    vm.runInContext('updateVisualization()', context);
    assert.equal(vm.runInContext('sensorVisualization.linePosition', context), 2.5);
    for (let i = 0; i < 6; i++) element('sensor-' + i).value = 0;
    vm.runInContext('updateVisualization()', context);
    assert.equal(vm.runInContext('sensorVisualization.lineDetected', context), false);
});
