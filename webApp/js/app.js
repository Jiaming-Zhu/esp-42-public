/**
 * Main Application Module
 * 
 * Handles UI interactions and connects serial communication with visualization
 */

// DOM Elements
const portSelector = document.getElementById('port-selector');
const baudRateInput = document.getElementById('baud-rate');
const connectButton = document.getElementById('connect-button');
const disconnectButton = document.getElementById('disconnect-button');
const refreshPortsButton = document.getElementById('refresh-ports');
const connectionStatus = document.getElementById('connection-status');
const sensorElements = [
    document.getElementById('sensor-0'),
    document.getElementById('sensor-1'),
    document.getElementById('sensor-2'),
    document.getElementById('sensor-3'),
    document.getElementById('sensor-4'),
    document.getElementById('sensor-5')
];
const linePositionElement = document.getElementById('line-position');

// Application state
let isConnected = false;
let selectedPort = null;

/**
 * Get translation for a key
 * @param {string} key - The translation key
 * @param {string} defaultText - Default text if translation is not available
 * @returns {string} The translated text
 */
function getTranslation(key, defaultText) {
    return window.i18n ? window.i18n.translate(key) : defaultText;
}

/**
 * Initialize the application
 */
function initApp() {
    // Check if Web Serial API is supported
    if (!serialCommunication.isSupported()) {
        alert(getTranslation('browserNotSupported', '您的浏览器不支持 Web Serial API。请使用 Chrome 或 Edge 浏览器。'));
        disableUI();
        connectionStatus.textContent = getTranslation('apiNotSupported', '不支持 Web Serial API');
        connectionStatus.classList.add('disconnected');
        return;
    }
    
    // Set up event listeners
    connectButton.addEventListener('click', connectToPort);
    disconnectButton.addEventListener('click', disconnectFromPort);
    refreshPortsButton.addEventListener('click', refreshPorts);
    
    // Set up data received callback
    serialCommunication.onDataReceived = handleDataReceived;
    
    // Initial port refresh
    refreshPorts();
}

/**
 * Refresh the list of available ports
 */
async function refreshPorts() {
    try {
        // Clear the port selector
        const placeholderText = getTranslation('portPlaceholder', '请选择端口');
        portSelector.innerHTML = `<option value="">${placeholderText}</option>`;
        
        // Get available ports
        const ports = await serialCommunication.listPorts();
        
        if (ports.length === 0) {
            // No ports available
            const option = document.createElement('option');
            option.textContent = getTranslation('noPortsAvailable', '没有可用的端口');
            option.disabled = true;
            portSelector.appendChild(option);
        } else {
            // Add each port to the selector
            const portLabel = getTranslation('portLabel', '端口');
            ports.forEach((port, index) => {
                const option = document.createElement('option');
                option.value = index;
                option.textContent = `${portLabel} ${index + 1}`;
                portSelector.appendChild(option);
            });
            
            // Enable the port selector
            portSelector.disabled = false;
        }
    } catch (error) {
        console.error('Error refreshing ports:', error);
        const errorMsg = getTranslation('refreshError', '刷新端口列表时出错:');
        alert(`${errorMsg} ${error.message}`);
    }
}

/**
 * Connect to the selected port
 */
async function connectToPort() {
    try {
        // Get the selected baud rate
        const baudRate = parseInt(baudRateInput.value);
        
        if (isNaN(baudRate) || baudRate < 1200 || baudRate > 115200) {
            alert(getTranslation('invalidBaudRate', '请输入有效的波特率 (1200-115200)'));
            return;
        }
        
        // Request a port from the user
        selectedPort = await serialCommunication.requestPort();
        
        // Connect to the port
        await serialCommunication.connect(selectedPort, baudRate);
        
        // Update UI
        isConnected = true;
        updateConnectionUI();
        
        // Show success message
        connectionStatus.textContent = `${getTranslation('connected', '已连接')} (${baudRate})`;
        connectionStatus.classList.remove('disconnected');
        connectionStatus.classList.add('connected');
    } catch (error) {
        console.error('Error connecting to port:', error);
        
        if (error.name === 'NotFoundError') {
            alert(getTranslation('deviceNotFound', '未找到串口设备。请确保设备已连接并且驱动程序已正确安装。'));
        } else {
            const errorMsg = getTranslation('connectionError', '连接到串口时出错:');
            alert(`${errorMsg} ${error.message}`);
        }
        
        // Reset connection state
        isConnected = false;
        selectedPort = null;
        updateConnectionUI();
    }
}

/**
 * Disconnect from the current port
 */
async function disconnectFromPort() {
    try {
        // Disconnect from the port
        await serialCommunication.disconnect();
        
        // Update UI
        isConnected = false;
        selectedPort = null;
        updateConnectionUI();
        
        // Show disconnected message
        connectionStatus.textContent = getTranslation('notConnected', '未连接');
        connectionStatus.classList.remove('connected');
        connectionStatus.classList.add('disconnected');
    } catch (error) {
        console.error('Error disconnecting from port:', error);
        const errorMsg = getTranslation('disconnectionError', '断开连接时出错:');
        alert(`${errorMsg} ${error.message}`);
    }
}

/**
 * Update the UI based on the connection state
 */
function updateConnectionUI() {
    if (isConnected) {
        // Connected state
        connectButton.disabled = true;
        disconnectButton.disabled = false;
        portSelector.disabled = true;
        baudRateInput.disabled = true;
        refreshPortsButton.disabled = true;
    } else {
        // Disconnected state
        connectButton.disabled = false;
        disconnectButton.disabled = true;
        portSelector.disabled = false;
        baudRateInput.disabled = false;
        refreshPortsButton.disabled = false;
    }
}

/**
 * Disable all UI elements (used when Web Serial API is not supported)
 */
function disableUI() {
    connectButton.disabled = true;
    disconnectButton.disabled = true;
    portSelector.disabled = true;
    baudRateInput.disabled = true;
    refreshPortsButton.disabled = true;
}

/**
 * Handle received data from the serial port
 * @param {Object} data - The parsed sensor data
 */
function handleDataReceived(data) {
    // Update the visualization
    if (sensorVisualization) {
        sensorVisualization.updateData(data);
    }
    
    // Update the text display
    const sensorLabel = getTranslation('sensorLabel', '传感器');
    const linePositionLabel = getTranslation('linePositionLabel', '白线位置');
    
    for (let i = 0; i < 6; i++) {
        sensorElements[i].textContent = `${sensorLabel} ${i + 1}: ${data.sensors[i].toFixed(2)}`;
    }
    
    linePositionElement.textContent = `${linePositionLabel}: ${data.linePosition.toFixed(2)}`;
}

// Initialize the application when the DOM is loaded
document.addEventListener('DOMContentLoaded', initApp);
