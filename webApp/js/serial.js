/**
 * USB telemetry reader. See ../README.md for the complete frame contract.
 * Lines without all fields (including Detected) never update measurements.
 */
class SerialCommunication {
    constructor() {
        this.port = null;
        this.reader = null;
        this.readTask = null;
        this.connecting = false;
        this.readingData = false;
        this.onDataReceived = null;
        this.onConnectionChange = null;
        this.onError = null;
        this.decoder = new TextDecoder();
        this.buffer = '';
        this.droppingLine = false;
        this.maxLineLength = 512;
    }

    isSupported() { return 'serial' in navigator; }

    async listPorts() {
        if (!this.isSupported()) throw new Error('Web Serial API is not supported');
        return navigator.serial.getPorts();
    }

    async requestPort() {
        if (!this.isSupported()) throw new Error('Web Serial API is not supported');
        return navigator.serial.requestPort();
    }

    async connect(port, baudRate) {
        if (this.port || this.connecting) throw new Error('A connection is already active');
        this.connecting = true;
        try {
            await port.open({ baudRate });
            this.port = port;
            this.decoder = new TextDecoder();
            this.buffer = '';
            this.droppingLine = false;
            if (!port.readable) throw new Error('Serial port is not readable');
            this.reader = port.readable.getReader();
            this.readingData = true;
            if (this.onConnectionChange) this.onConnectionChange(true);
            this.readTask = this.startReading(port, this.reader);
        } catch (error) {
            if (this.port) {
                try { await port.close(); } catch (_) { /* Already disconnected. */ }
            }
            this.port = null;
            throw error;
        } finally {
            this.connecting = false;
        }
    }

    async startReading(port, reader) {
        try {
            while (this.readingData) {
                const { value, done } = await reader.read();
                if (done) break;
                this.processData(this.decoder.decode(value, { stream: true }));
            }
        } catch (error) {
            if (this.readingData && this.onError) this.onError(error);
        } finally {
            this.readingData = false;
            reader.releaseLock();
            this.reader = null;
            try { await port.close(); } catch (_) { /* Device may have been unplugged. */ }
            this.port = null;
            this.buffer = '';
            this.droppingLine = false;
            if (this.onConnectionChange) this.onConnectionChange(false);
        }
    }

    processData(data) {
        // Discard an overlong line through its newline; never parse a truncated tail.
        for (const character of data) {
            if (character === '\n') {
                if (!this.droppingLine && this.buffer.trim()) this.parseLine(this.buffer.trim());
                this.buffer = '';
                this.droppingLine = false;
            } else if (!this.droppingLine) {
                if (this.buffer.length >= this.maxLineLength) {
                    this.buffer = '';
                    this.droppingLine = true;
                } else {
                    this.buffer += character;
                }
            }
        }
    }

    parseLine(line) {
        const fields = new Map();
        for (const part of line.split(/\s+/)) {
            const match = /^([0-5]|Line|Detected):([0-9]+(?:\.[0-9]+)?)$/.exec(part);
            if (!match || fields.has(match[1])) return false;
            fields.set(match[1], Number(match[2]));
        }
        if (fields.size !== 8) return false;
        const sensors = Array.from({ length: 6 }, (_, i) => fields.get(String(i)));
        const position = fields.get('Line');
        const detected = fields.get('Detected');
        if (sensors.some(value => !Number.isFinite(value) || value < 0 || value > 1) ||
            !Number.isFinite(position) || position < 0 || position > 5 ||
            (detected !== 0 && detected !== 1) ||
            Boolean(detected) !== sensors.some(value => value > 0)) return false;

        if (this.onDataReceived) {
            this.onDataReceived({
                sensors,
                linePosition: position,
                lineDetected: Boolean(detected)
            });
        }
        return true;
    }

    async disconnect() {
        this.readingData = false;
        if (this.reader) {
            try { await this.reader.cancel(); } catch (_) { /* Read loop owns cleanup. */ }
        }
        if (this.readTask) await this.readTask;
        this.readTask = null;
    }
}

const serialCommunication = new SerialCommunication();
