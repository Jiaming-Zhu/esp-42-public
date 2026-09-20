// A line slider generates ideal calibrated readings; sensor sliders edit them.
// The displayed position always comes from the same weighted-average definition.
function updateVisualization() {
    const readings = Array.from({length: 6}, (_, i) => {
        const raw = Number(document.getElementById(`sensor-${i}`).value);
        document.getElementById(`sensor-${i}-value`).textContent = raw.toFixed(2);
        return raw < 0.3 ? 0 : raw;
    });
    const sum = readings.reduce((total, value) => total + value, 0);
    const position = sum ? readings.reduce((total, value, i) => total + value * i, 0) / sum : 2.5;
    sensorVisualization.updateData({sensors: readings, linePosition: position, lineDetected: sum > 0});
    const label = window.i18n.translate('sensorLabel');
    for (let i = 0; i < 6; i++) {
        document.getElementById(`sensor-reading-${i}`).textContent = `${label} ${i + 1}: ${readings[i].toFixed(2)}`;
    }
    const text = sum ? position.toFixed(2) : window.i18n.translate('lineLost');
    document.getElementById('line-position-display').textContent = `${window.i18n.translate('linePositionLabel')}: ${text}`;
}

function generateReadings(position) {
    for (let i = 0; i < 6; i++) {
        const distance = Math.abs(i - position) * 10;
        const value = distance < 8.5 ? 1 - distance / 8.5 * 0.8 : 0.05;
        document.getElementById(`sensor-${i}`).value = value;
    }
    document.getElementById('line-position-value').textContent = position.toFixed(2);
    updateVisualization();
}

window.addEventListener('load', () => {
    const positionSlider = document.getElementById('line-position');
    let animationId = null;
    const stop = () => {
        if (animationId !== null) clearInterval(animationId);
        animationId = null;
    };
    positionSlider.addEventListener('input', () => {
        stop();
        generateReadings(Number(positionSlider.value));
    });
    for (let i = 0; i < 6; i++) {
        document.getElementById(`sensor-${i}`).addEventListener('input', () => {
            stop();
            updateVisualization();
        });
    }
    document.getElementById('start-animation').addEventListener('click', () => {
        if (animationId !== null) return;
        const started = Date.now();
        animationId = setInterval(() => {
            const cycle = ((Date.now() - started) % 10000) / 10000;
            const position = cycle < 0.5 ? cycle * 10 : 10 - cycle * 10;
            positionSlider.value = position;
            generateReadings(position);
        }, 50);
    });
    document.getElementById('stop-animation').addEventListener('click', stop);
    document.getElementById('reset-values').addEventListener('click', () => {
        stop();
        positionSlider.value = 2.5;
        generateReadings(2.5);
    });
    window.addEventListener('languagechange', updateVisualization);
    generateReadings(2.5);
});
