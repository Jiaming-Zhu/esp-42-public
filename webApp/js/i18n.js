/**
 * Internationalization Module
 * 
 * Handles language switching and text translations
 */

// Translation object with all UI text in Chinese and English
const translations = {
    'zh': {
        // Common
        'appTitle': '红外传感器可视化',
        'demoTitle': '红外传感器可视化演示',
        
        // Connection panel
        'serialConnection': '串口连接',
        'portLabel': 'COM 端口:',
        'portPlaceholder': '选择新端口…',
        'baudRateLabel': '波特率:',
        'connectButton': '连接',
        'disconnectButton': '断开连接',
        'refreshButton': '刷新端口',
        'notConnected': '未连接',
        'connected': '已连接',
        
        // Visualization panel
        'visualizationTitle': '传感器数据可视化',
        'sensorReadingsTitle': '传感器读数',
        'sensorLabel': '传感器',
        'linePositionLabel': '白线位置',
        'lineLost': '未检测到线',
        'topAreaTitle': '白线位置可视化',
        'bottomAreaTitle': '传感器读数柱状图',
        
        // Demo controls
        'demoControls': '演示控制',
        'linePositionControl': '白线位置 (0-5):',
        'positionLabel': '位置',
        'sensorReadingsControl': '传感器读数:',
        'startAnimation': '开始动画',
        'stopAnimation': '停止动画',
        'resetValues': '重置值',
        
        // Error messages
        'browserNotSupported': '您的浏览器不支持 Web Serial API。请使用 Chrome 或 Edge 浏览器。',
        'apiNotSupported': '不支持 Web Serial API',
        'noPortsAvailable': '没有可用的端口',
        'portLabel': '端口',
        'refreshError': '刷新端口列表时出错:',
        'invalidBaudRate': '请输入有效的波特率 (1200-115200)',
        'deviceNotFound': '未找到串口设备。请确保设备已连接并且驱动程序已正确安装。',
        'connectionError': '连接到串口时出错:',
        'disconnectionError': '断开连接时出错:'
    },
    'en': {
        // Common
        'appTitle': 'IR Sensor Visualization',
        'demoTitle': 'IR Sensor Visualization Demo',
        
        // Connection panel
        'serialConnection': 'Serial Connection',
        'portLabel': 'COM Port:',
        'portPlaceholder': 'Choose a new port…',
        'baudRateLabel': 'Baud Rate:',
        'connectButton': 'Connect',
        'disconnectButton': 'Disconnect',
        'refreshButton': 'Refresh Ports',
        'notConnected': 'Not Connected',
        'connected': 'Connected',
        
        // Visualization panel
        'visualizationTitle': 'Sensor Data Visualization',
        'sensorReadingsTitle': 'Sensor Readings',
        'sensorLabel': 'Sensor',
        'linePositionLabel': 'Line Position',
        'lineLost': 'Line not detected',
        'topAreaTitle': 'Line Position Visualization',
        'bottomAreaTitle': 'Sensor Readings Chart',
        
        // Demo controls
        'demoControls': 'Demo Controls',
        'linePositionControl': 'Line Position (0-5):',
        'positionLabel': 'Position',
        'sensorReadingsControl': 'Sensor Readings:',
        'startAnimation': 'Start Animation',
        'stopAnimation': 'Stop Animation',
        'resetValues': 'Reset Values',
        
        // Error messages
        'browserNotSupported': 'Your browser does not support the Web Serial API. Please use Chrome or Edge.',
        'apiNotSupported': 'Web Serial API not supported',
        'noPortsAvailable': 'No ports available',
        'portLabel': 'Port',
        'refreshError': 'Error refreshing ports:',
        'invalidBaudRate': 'Please enter a valid baud rate (1200-115200)',
        'deviceNotFound': 'Serial device not found. Make sure the device is connected and drivers are installed correctly.',
        'connectionError': 'Error connecting to port:',
        'disconnectionError': 'Error disconnecting from port:'
    }
};

// Default language
let currentLanguage = 'zh';

// Initialize language from localStorage if available
function initLanguage() {
    const savedLanguage = localStorage.getItem('language');
    if (savedLanguage && translations[savedLanguage]) {
        currentLanguage = savedLanguage;
    }
    
    // Update the language toggle button state
    const langToggle = document.getElementById('language-toggle');
    if (langToggle) {
        langToggle.textContent = currentLanguage === 'zh' ? 'English' : '中文';
    }
    
    // Apply translations
    applyTranslations();
}

// Toggle between languages
function toggleLanguage() {
    currentLanguage = currentLanguage === 'zh' ? 'en' : 'zh';
    
    // Save preference to localStorage
    localStorage.setItem('language', currentLanguage);
    
    // Update button text
    const langToggle = document.getElementById('language-toggle');
    if (langToggle) {
        langToggle.textContent = currentLanguage === 'zh' ? 'English' : '中文';
    }
    
    // Apply translations
    applyTranslations();
}

// Apply translations to all elements with data-i18n attribute
function applyTranslations() {
    const elements = document.querySelectorAll('[data-i18n]');
    
    elements.forEach(element => {
        const key = element.getAttribute('data-i18n');
        if (translations[currentLanguage][key]) {
            // For input elements, set placeholder if specified
            if (element.tagName === 'INPUT' && element.hasAttribute('data-i18n-placeholder')) {
                element.placeholder = translations[currentLanguage][key];
            } 
            // For other elements, set text content
            else {
                element.textContent = translations[currentLanguage][key];
            }
        }
    });
    
    // Update document title
    if (document.title.includes('演示') || document.title.includes('Demo')) {
        document.title = translations[currentLanguage]['demoTitle'];
    } else {
        document.title = translations[currentLanguage]['appTitle'];
    }
    
    // Update visualization if it exists
    if (typeof sensorVisualization !== 'undefined' && sensorVisualization) {
        sensorVisualization.draw();
    }
    
    // Update sensor readings and line position display
    updateDisplayTexts();
    window.dispatchEvent(new Event('languagechange'));
}

// Update sensor readings and line position display with current language
function updateDisplayTexts() {
    // Update sensor readings display
    const sensorLabel = translations[currentLanguage]['sensorLabel'] || '传感器';
    const linePositionLabel = translations[currentLanguage]['linePositionLabel'] || '白线位置';
    
    // Update sensor readings if they exist
    for (let i = 0; i < 6; i++) {
        const sensorElement = document.getElementById(`sensor-${i}`) || 
                             document.getElementById(`sensor-reading-${i}`);
        if (sensorElement && sensorElement.textContent) {
            // Extract the value safely
            let value = '0.00';
            const parts = sensorElement.textContent.split(':');
            if (parts.length > 1 && parts[1]) {
                value = parts[1].trim();
            }
            sensorElement.textContent = `${sensorLabel} ${i + 1}: ${value}`;
        }
    }
    
    // Update line position if it exists
    const linePositionElement = document.getElementById('line-position') || 
                               document.getElementById('line-position-display');
    if (linePositionElement && linePositionElement.textContent) {
        // Extract the value safely
        let value = '0.00';
        const parts = linePositionElement.textContent.split(':');
        if (parts.length > 1 && parts[1]) {
            value = parts[1].trim();
        }
        linePositionElement.textContent = `${linePositionLabel}: ${value}`;
    }
}

// Add language toggle button to the page
function addLanguageToggle() {
    // Create language toggle button if it doesn't exist
    if (!document.getElementById('language-toggle')) {
        const container = document.querySelector('.container');
        
        if (container) {
            const langToggle = document.createElement('button');
            langToggle.id = 'language-toggle';
            langToggle.className = 'language-toggle';
            langToggle.textContent = currentLanguage === 'zh' ? 'English' : '中文';
            langToggle.addEventListener('click', toggleLanguage);
            
            // Insert after the h1 title
            const title = container.querySelector('h1');
            if (title && title.nextSibling) {
                container.insertBefore(langToggle, title.nextSibling);
            } else {
                container.insertBefore(langToggle, container.firstChild);
            }
        }
    }
}

// Initialize when the DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    addLanguageToggle();
    initLanguage();
});

// Export functions for use in other modules
window.i18n = {
    translate: (key) => translations[currentLanguage][key] || key,
    getCurrentLanguage: () => currentLanguage,
    toggleLanguage: toggleLanguage,
    applyTranslations: applyTranslations
};
