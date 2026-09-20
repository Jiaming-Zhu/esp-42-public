const portSelector = document.getElementById('port-selector');
const baudRateInput = document.getElementById('baud-rate');
const connectButton = document.getElementById('connect-button');
const disconnectButton = document.getElementById('disconnect-button');
const refreshPortsButton = document.getElementById('refresh-ports');
const connectionStatus = document.getElementById('connection-status');
const sensorElements = Array.from({length: 6}, (_, i) => document.getElementById(`sensor-${i}`));
const linePositionElement = document.getElementById('line-position');

let isConnected = false;
let connecting = false;
let availablePorts = [];
let lastData = null;

function getTranslation(key, fallback) {
    return window.i18n ? window.i18n.translate(key) : fallback;
}

function updateConnectionUI() {
    connectButton.disabled = connecting || isConnected;
    disconnectButton.disabled = connecting || !isConnected;
    portSelector.disabled = baudRateInput.disabled = refreshPortsButton.disabled = connecting || isConnected;
    connectionStatus.textContent = getTranslation(
        isConnected ? 'connected' : 'notConnected', isConnected ? 'Connected' : 'Disconnected');
    connectionStatus.classList.toggle('connected', isConnected);
    connectionStatus.classList.toggle('disconnected', !isConnected);
}

async function refreshPorts() {
    try {
        availablePorts = await serialCommunication.listPorts();
        portSelector.replaceChildren();
        const placeholder = document.createElement('option');
        placeholder.value = '';
        placeholder.textContent = getTranslation('portPlaceholder', 'Choose a new port');
        portSelector.appendChild(placeholder);
        availablePorts.forEach((port, index) => {
            const option = document.createElement('option');
            option.value = String(index);
            option.textContent = `${getTranslation('portLabel', 'Port')} ${index + 1}`;
            portSelector.appendChild(option);
        });
    } catch (error) {
        alert(`${getTranslation('refreshError', 'Refresh failed:')} ${error.message}`);
    }
}

async function connectToPort() {
    if (connecting || isConnected) return;
    const baudRate = Number(baudRateInput.value);
    if (!Number.isInteger(baudRate) || baudRate < 1200 || baudRate > 115200) {
        alert(getTranslation('invalidBaudRate', 'Invalid baud rate'));
        return;
    }
    connecting = true;
    updateConnectionUI();
    try {
        const selected = portSelector.value === '' ? null : availablePorts[Number(portSelector.value)];
        const port = selected || await serialCommunication.requestPort();
        await serialCommunication.connect(port, baudRate);
    } catch (error) {
        if (error.name !== 'NotFoundError') {
            alert(`${getTranslation('connectionError', 'Connection failed:')} ${error.message}`);
        }
    } finally {
        connecting = false;
        updateConnectionUI();
    }
}

async function disconnectFromPort() {
    await serialCommunication.disconnect();
}

function renderData() {
    const sensorLabel = getTranslation('sensorLabel', 'Sensor');
    const lineLabel = getTranslation('linePositionLabel', 'Line position');
    sensorElements.forEach((element, i) => {
        element.textContent = `${sensorLabel} ${i + 1}: ${lastData ? lastData.sensors[i].toFixed(2) : '--'}`;
    });
    const position = !lastData ? '--' : lastData.lineDetected
        ? lastData.linePosition.toFixed(2) : getTranslation('lineLost', 'Line not detected');
    linePositionElement.textContent = `${lineLabel}: ${position}`;
}

function handleDataReceived(data) {
    lastData = data;
    if (sensorVisualization) sensorVisualization.updateData(data);
    renderData();
}

function initApp() {
    renderData();
    if (!serialCommunication.isSupported()) {
        [connectButton, disconnectButton, portSelector, baudRateInput, refreshPortsButton]
            .forEach(element => { element.disabled = true; });
        connectionStatus.textContent = getTranslation('apiNotSupported', 'Web Serial API is not supported');
        return;
    }
    connectButton.addEventListener('click', connectToPort);
    disconnectButton.addEventListener('click', disconnectFromPort);
    refreshPortsButton.addEventListener('click', refreshPorts);
    serialCommunication.onDataReceived = handleDataReceived;
    serialCommunication.onError = error => console.error('Serial read failed:', error);
    serialCommunication.onConnectionChange = connected => {
        isConnected = connected;
        lastData = null;
        if (sensorVisualization) sensorVisualization.clearData();
        renderData();
        updateConnectionUI();
    };
    window.addEventListener('languagechange', () => {
        updateConnectionUI();
        renderData();
    });
    updateConnectionUI();
    refreshPorts();
}

document.addEventListener('DOMContentLoaded', initApp);
