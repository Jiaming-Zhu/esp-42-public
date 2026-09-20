/**
 * Visualization Module
 * 
 * Handles visualization of sensor data and white line position
 */

class SensorVisualization {
    constructor(canvasId) {
        this.canvas = document.getElementById(canvasId);
        this.ctx = this.canvas.getContext('2d');
        
        // Physical dimensions (in mm)
        this.sensorWidth = 5.8;   // 5.8mm (swapped for vertical orientation)
        this.sensorHeight = 10.2; // 10.2mm (swapped for vertical orientation)
        this.sensorSpacing = 10;  // 10mm (1cm)
        this.lineWidth = 17;      // 17mm (±3mm)
        
        // Visualization settings
        this.maxSensorValue = 1.0;
        this.barMaxHeight = 150;
        this.barWidth = 40;
        this.barSpacing = 20;
        this.barBottomMargin = 40;
        
        // Layout settings
        this.canvasPadding = 20;
        this.dividerHeight = 3;
        this.dividerMargin = 30;
        this.topAreaHeight = 200; // Height of the top area (white line visualization)
        this.sensorAreaHeight = 80; // Height of the sensor representation
        
        // Colors
        this.barColor = '#4CAF50';
        this.barBorderColor = '#2E7D32';
        this.sensorColor = '#333';
        this.lineColor = '#FFF';
        this.lineBorderColor = '#333';
        this.backgroundColor = '#F5F5F5';
        this.gridColor = '#DDD';
        this.dividerColor = '#AAA';
        this.topAreaBackgroundColor = '#E8F5E9'; // Light green background for top area
        
        // Data
        this.sensorData = [0, 0, 0, 0, 0, 0];
        this.linePosition = 2.5;
        this.lineDetected = null;
        
        // Calculate scale factor (pixels per mm)
        this.calculateScaleFactor();
        
        // Initial draw
        this.draw();
        
        // Handle window resize
        window.addEventListener('resize', () => {
            this.calculateScaleFactor();
            this.draw();
        });
    }
    
    /**
     * Calculate the scale factor for converting mm to pixels
     */
    calculateScaleFactor() {
        // Total width of all sensors and spaces between them
        const totalPhysicalWidth = this.sensorWidth + this.sensorSpacing * 5;
        
        // Calculate scale factor (pixels per mm)
        this.scaleFactor = Math.min(
            (this.canvas.width * 0.8) / totalPhysicalWidth,
            (this.sensorAreaHeight - 25) / this.sensorHeight
        );
        
        // Calculate positions for sensors and bars
        this.calculatePositions();
    }
    
    /**
     * Calculate positions for sensors and bars
     */
    calculatePositions() {
        // Calculate the starting X position to center the visualization
        const totalWidth = (this.barWidth * 6) + (this.barSpacing * 5);
        this.startX = (this.canvas.width - totalWidth) / 2;
        
        // Calculate Y positions for different areas
        this.topAreaY = this.canvasPadding + 50; // Start of top area (after title)
        this.dividerY = this.topAreaY + this.topAreaHeight; // Position of the divider
        this.bottomAreaY = this.dividerY + this.dividerHeight + this.dividerMargin; // Start of bottom area
        this.bottomY = this.bottomAreaY + this.barMaxHeight; // Bottom of the bar charts
        
        // Calculate positions for each sensor and bar
        this.sensorPositions = [];
        this.barPositions = [];
        
        for (let i = 0; i < 6; i++) {
            // Bar position (in bottom area)
            const barX = this.startX + (i * (this.barWidth + this.barSpacing));
            this.barPositions.push({
                x: barX,
                y: this.bottomY,
                width: this.barWidth
            });
            
            // Sensor position (in top area, vertically oriented)
            const sensorX = this.canvas.width / 2 + (i - 2.5) * this.sensorSpacing * this.scaleFactor -
                            this.sensorWidth * this.scaleFactor / 2;
            const sensorY = this.topAreaY + this.topAreaHeight - this.sensorAreaHeight;
            
            this.sensorPositions.push({
                x: sensorX,
                y: sensorY,
                width: this.sensorWidth * this.scaleFactor,
                height: this.sensorHeight * this.scaleFactor
            });
        }
    }
    
    /**
     * Update the sensor data and line position
     * @param {Object} data - The sensor data object
     */
    updateData(data) {
        this.sensorData = data.sensors;
        this.linePosition = data.linePosition;
        this.lineDetected = data.lineDetected;
        this.draw();
    }

    clearData() {
        this.sensorData = [0, 0, 0, 0, 0, 0];
        this.lineDetected = null;
        this.draw();
    }
    
    /**
     * Draw the visualization
     */
    draw() {
        // Clear the canvas
        this.ctx.fillStyle = this.backgroundColor;
        this.ctx.fillRect(0, 0, this.canvas.width, this.canvas.height);
        
        // Draw top area background
        this.ctx.fillStyle = this.topAreaBackgroundColor;
        this.ctx.fillRect(
            this.canvasPadding, 
            this.topAreaY, 
            this.canvas.width - (this.canvasPadding * 2), 
            this.topAreaHeight
        );
        
        // Draw area divider
        this.drawDivider();
        
        // Draw grid lines for bar chart
        this.drawGrid();
        
        // Draw white line in top area
        this.drawWhiteLine();
        
        // Draw sensors in top area
        this.drawSensors();
        
        // Draw bars for sensor values in bottom area
        this.drawBars();
        
        // Draw labels
        this.drawLabels();
    }
    
    /**
     * Draw the divider between top and bottom areas
     */
    drawDivider() {
        this.ctx.fillStyle = this.dividerColor;
        this.ctx.fillRect(
            this.canvasPadding, 
            this.dividerY, 
            this.canvas.width - (this.canvasPadding * 2), 
            this.dividerHeight
        );
    }
    
    /**
     * Draw grid lines for the bar chart
     */
    drawGrid() {
        this.ctx.strokeStyle = this.gridColor;
        this.ctx.lineWidth = 1;
        
        // Draw horizontal grid lines in bottom area
        for (let i = 0; i <= 10; i++) {
            const y = this.bottomY - (i * (this.barMaxHeight / 10));
            
            this.ctx.beginPath();
            this.ctx.moveTo(this.startX - 10, y);
            this.ctx.lineTo(this.startX + (this.barWidth * 6) + (this.barSpacing * 5) + 10, y);
            this.ctx.stroke();
            
            // Draw value labels
            this.ctx.fillStyle = '#666';
            this.ctx.font = '10px Arial';
            this.ctx.textAlign = 'right';
            this.ctx.fillText((i / 10).toFixed(1), this.startX - 15, y + 3);
        }
    }
    
    /**
     * Draw bars for sensor values in the bottom area
     */
    drawBars() {
        for (let i = 0; i < 6; i++) {
            const barHeight = (this.sensorData[i] / this.maxSensorValue) * this.barMaxHeight;
            const barPos = this.barPositions[i];
            
            // Draw bar
            this.ctx.fillStyle = this.barColor;
            this.ctx.fillRect(barPos.x, barPos.y - barHeight, barPos.width, barHeight);
            
            // Draw bar border
            this.ctx.strokeStyle = this.barBorderColor;
            this.ctx.lineWidth = 1;
            this.ctx.strokeRect(barPos.x, barPos.y - barHeight, barPos.width, barHeight);
            
            // Draw value text
            this.ctx.fillStyle = '#000';
            this.ctx.font = '12px Arial';
            this.ctx.textAlign = 'center';
            this.ctx.fillText(
                this.sensorData[i].toFixed(2),
                barPos.x + (barPos.width / 2),
                barPos.y - barHeight - 5
            );
            
            // Draw sensor number
            this.ctx.fillStyle = '#000';
            this.ctx.font = '12px Arial';
            this.ctx.textAlign = 'center';
            this.ctx.fillText(
                `${i + 1}`,
                barPos.x + (barPos.width / 2),
                barPos.y + 15
            );
        }
    }
    
    /**
     * Draw sensors in the top area
     */
    drawSensors() {
        for (let i = 0; i < 6; i++) {
            const sensorPos = this.sensorPositions[i];
            
            // Draw sensor (vertical rectangle)
            this.ctx.fillStyle = this.sensorColor;
            this.ctx.fillRect(
                sensorPos.x,
                sensorPos.y,
                sensorPos.width,
                sensorPos.height
            );
            
            // Draw sensor border
            this.ctx.strokeStyle = '#000';
            this.ctx.lineWidth = 1;
            this.ctx.strokeRect(
                sensorPos.x,
                sensorPos.y,
                sensorPos.width,
                sensorPos.height
            );
            
            // Draw sensor label
            this.ctx.fillStyle = '#000';
            this.ctx.font = 'bold 12px Arial';
            this.ctx.textAlign = 'center';
            this.ctx.fillText(
                `${i + 1}`,
                sensorPos.x + (sensorPos.width / 2),
                sensorPos.y + sensorPos.height + 15
            );
        }
    }
    
    /**
     * Draw white line in the top area
     */
    drawWhiteLine() {
        if (this.lineDetected !== true) return;
        // Calculate line position based on weighted average
        // linePosition is between 0 and 5, matching the firmware sensor indices.
        
        // Convert to pixel position
        let lineX;
        
        // If linePosition is between 0 and 5, interpolate between sensors
        if (this.linePosition >= 0 && this.linePosition <= 5) {
            const index = Math.floor(this.linePosition);
            const fraction = this.linePosition - index;
            
            if (index < 5) {
                // Interpolate between two sensors
                const pos1 = this.sensorPositions[index];
                const pos2 = this.sensorPositions[index + 1];
                
                lineX = pos1.x + (pos1.width / 2) + 
                        fraction * ((pos2.x + (pos2.width / 2)) - (pos1.x + (pos1.width / 2)));
            } else {
                // Use the last sensor position
                const pos = this.sensorPositions[5];
                lineX = pos.x + (pos.width / 2);
            }
        } else if (this.linePosition < 0) {
            // Use the first sensor position
            const pos = this.sensorPositions[0];
            lineX = pos.x + (pos.width / 2);
        } else {
            // Use the last sensor position
            const pos = this.sensorPositions[5];
            lineX = pos.x + (pos.width / 2);
        }
        
        // Calculate line width in pixels
        const lineWidthPx = this.lineWidth * this.scaleFactor;
        
        // Draw the line in the top area
        this.ctx.fillStyle = this.lineColor;
        this.ctx.fillRect(
            lineX - (lineWidthPx / 2),
            this.topAreaY + 10,
            lineWidthPx,
            this.topAreaHeight - this.sensorAreaHeight - 20
        );
        
        // Draw line border
        this.ctx.strokeStyle = this.lineBorderColor;
        this.ctx.lineWidth = 2;
        this.ctx.strokeRect(
            lineX - (lineWidthPx / 2),
            this.topAreaY + 10,
            lineWidthPx,
            this.topAreaHeight - this.sensorAreaHeight - 20
        );
    }
    
    /**
     * Draw labels
     */
    drawLabels() {
        // Get translations if i18n is available
        const getTranslation = (key, defaultText) => {
            return window.i18n ? window.i18n.translate(key) : defaultText;
        };
        
        const visualizationTitle = getTranslation('visualizationTitle', '传感器数据可视化');
        const linePositionLabel = getTranslation('linePositionLabel', '白线位置');
        const topAreaTitle = getTranslation('topAreaTitle', '白线位置可视化');
        const bottomAreaTitle = getTranslation('bottomAreaTitle', '传感器读数柱状图');
        
        // Draw main title
        this.ctx.fillStyle = '#000';
        this.ctx.font = 'bold 16px Arial';
        this.ctx.textAlign = 'center';
        this.ctx.fillText(
            visualizationTitle,
            this.canvas.width / 2,
            20
        );
        
        // Draw line position value
        this.ctx.fillStyle = '#000';
        this.ctx.font = 'bold 14px Arial';
        this.ctx.textAlign = 'center';
        this.ctx.fillText(
            `${linePositionLabel}: ${this.lineDetected === null ? '--' : this.lineDetected ? this.linePosition.toFixed(2) : getTranslation('lineLost', '未检测到线')}`,
            this.canvas.width / 2,
            45
        );
        
        // Draw top area title
        this.ctx.fillStyle = '#000';
        this.ctx.font = 'bold 14px Arial';
        this.ctx.textAlign = 'left';
        this.ctx.fillText(
            topAreaTitle,
            this.canvasPadding,
            this.topAreaY - 10
        );
        
        // Draw bottom area title
        this.ctx.fillStyle = '#000';
        this.ctx.font = 'bold 14px Arial';
        this.ctx.textAlign = 'left';
        this.ctx.fillText(
            bottomAreaTitle,
            this.canvasPadding,
            this.bottomAreaY - 10
        );
    }
}

// Create a global instance of the SensorVisualization class
let sensorVisualization = null;

// Initialize the visualization when the window loads
window.addEventListener('load', () => {
    sensorVisualization = new SensorVisualization('sensor-canvas');
});
