/**
 * Serial Communication Module
 * 
 * Handles communication with the STM32 microcontroller via Web Serial API
 */

class SerialCommunication {
    constructor() {
        this.port = null;
        this.reader = null;
        this.readingData = false;
        this.onDataReceived = null;
        this.decoder = new TextDecoder();
        this.buffer = '';
    }

    /**
     * Check if Web Serial API is supported by the browser
     * @returns {boolean} True if supported, false otherwise
     */
    isSupported() {
        return 'serial' in navigator;
    }

    /**
     * Get a list of available serial ports
     * @returns {Promise<Array>} Array of available ports
     */
    async listPorts() {
        if (!this.isSupported()) {
            throw new Error('Web Serial API is not supported in this browser');
        }
        
        // Get all serial ports the user has previously granted access to
        const ports = await navigator.serial.getPorts();
        return ports;
    }

    /**
     * Request access to a serial port
     * @returns {Promise<SerialPort>} The selected serial port
     */
    async requestPort() {
        if (!this.isSupported()) {
            throw new Error('Web Serial API is not supported in this browser');
        }
        
        try {
            // Show a port picker and request access to a port
            const port = await navigator.serial.requestPort();
            return port;
        } catch (error) {
            console.error('Error requesting serial port:', error);
            throw error;
        }
    }

    /**
     * Connect to a serial port with the specified baud rate
     * @param {SerialPort} port - The serial port to connect to
     * @param {number} baudRate - The baud rate to use
     * @returns {Promise<void>}
     */
    async connect(port, baudRate) {
        try {
            this.port = port;
            
            // Open the port with the specified baud rate
            await this.port.open({ baudRate });
            
            console.log(`Connected to serial port at ${baudRate} baud`);
            
            // Start reading data
            this.startReading();
            
            return true;
        } catch (error) {
            console.error('Error connecting to serial port:', error);
            this.port = null;
            throw error;
        }
    }

    /**
     * Start reading data from the serial port
     */
    async startReading() {
        if (!this.port || !this.port.readable) {
            console.error('Cannot start reading: port is not open or not readable');
            return;
        }
        
        this.readingData = true;
        
        // Create a reader from the port's readable stream
        this.reader = this.port.readable.getReader();
        
        try {
            while (this.readingData) {
                const { value, done } = await this.reader.read();
                
                if (done) {
                    // The stream has been canceled
                    break;
                }
                
                // Decode the received data
                const decodedData = this.decoder.decode(value);
                this.processData(decodedData);
            }
        } catch (error) {
            console.error('Error reading from serial port:', error);
        } finally {
            // Release the reader
            this.reader.releaseLock();
            this.reader = null;
        }
    }

    /**
     * Process the received data
     * @param {string} data - The received data
     */
    processData(data) {
        // Add the new data to the buffer
        this.buffer += data;
        
        // Look for complete lines in the buffer
        const lines = this.buffer.split('\n');
        
        // If we have at least one complete line (ending with a newline)
        if (lines.length > 1) {
            // Process all complete lines except the last one (which might be incomplete)
            for (let i = 0; i < lines.length - 1; i++) {
                const line = lines[i].trim();
                if (line) {
                    this.parseLine(line);
                }
            }
            
            // Keep the last (potentially incomplete) line in the buffer
            this.buffer = lines[lines.length - 1];
        }
    }

    /**
     * Parse a line of data from the STM32
     * @param {string} line - The line to parse
     */
    parseLine(line) {
        try {
            // Expected format: 0:0.xx 1:0.xx 2:0.xx 3:0.xx 4:0.xx 5:0.xx Line:0.xx
            const sensorData = {
                sensors: [0, 0, 0, 0, 0, 0],
                linePosition: 0
            };
            
            // Split the line by spaces
            const parts = line.split(' ');
            
            // Parse each part
            for (const part of parts) {
                if (part.startsWith('Line:')) {
                    // Parse line position
                    sensorData.linePosition = parseFloat(part.substring(5));
                } else {
                    // Parse sensor reading (format: index:value)
                    const [indexStr, valueStr] = part.split(':');
                    const index = parseInt(indexStr);
                    const value = parseFloat(valueStr);
                    
                    if (!isNaN(index) && !isNaN(value) && index >= 0 && index < 6) {
                        sensorData.sensors[index] = value;
                    }
                }
            }
            
            // Call the callback with the parsed data
            if (this.onDataReceived) {
                this.onDataReceived(sensorData);
            }
        } catch (error) {
            console.error('Error parsing data line:', error, line);
        }
    }

    /**
     * Disconnect from the serial port
     * @returns {Promise<void>}
     */
    async disconnect() {
        if (!this.port) {
            console.warn('Cannot disconnect: no port is connected');
            return;
        }
        
        try {
            // Stop reading
            this.readingData = false;
            
            if (this.reader) {
                await this.reader.cancel();
            }
            
            // Close the port
            await this.port.close();
            console.log('Disconnected from serial port');
            
            this.port = null;
            this.buffer = '';
            
            return true;
        } catch (error) {
            console.error('Error disconnecting from serial port:', error);
            throw error;
        }
    }
}

// Create a global instance of the SerialCommunication class
const serialCommunication = new SerialCommunication();
