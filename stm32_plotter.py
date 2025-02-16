import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque
import re

# Configure serial connection
ser = serial.Serial('COM5', 9600, timeout=1)

# Create fixed-size deques for storing data
MAX_POINTS = 100
time_points = deque(maxlen=MAX_POINTS)
target_speed = deque(maxlen=MAX_POINTS)
current_speed = deque(maxlen=MAX_POINTS)
data_count = 0

# Create figure and axis
fig, ax = plt.subplots(figsize=(10, 6))
target_line, = ax.plot([], [], 'b-', label='Target Speed')
current_line, = ax.plot([], [], 'r-', label='Current Speed')

# Configure plot
ax.set_title('STM32 Speed Data')
ax.set_xlabel('Samples')
ax.set_ylabel('Speed')
ax.grid(True)
ax.legend()

# Initialize plot
def init():
    ax.set_xlim(0, MAX_POINTS)
    ax.set_ylim(0, 100)  # Initial y-range, will auto-adjust
    return []  # Return empty list since blit is False

# Update animation function
def update(frame):
    global data_count
    
    if ser.in_waiting:
        try:
            # Read and decode serial data
            data = ser.readline().decode('utf-8').strip()
            
            # Print original message from STM32
            print(f"STM32 Raw Data: {data}")
            
            # Parse data using regex
            match = re.search(r'T1:(\d+) C1:(\d+\.\d+)', data)
            if match:
                t_speed = float(match.group(1))
                c_speed = float(match.group(2))
                
                # Add new data points
                time_points.append(data_count)
                target_speed.append(t_speed)
                current_speed.append(c_speed)
                data_count += 1
                
                # Update line data
                target_line.set_data(list(time_points), list(target_speed))
                current_line.set_data(list(time_points), list(current_speed))
                
                # Adjust y-axis limits if needed
                if len(target_speed) > 0 and len(current_speed) > 0:
                    ymin = min(min(target_speed), min(current_speed))
                    ymax = max(max(target_speed), max(current_speed))
                    margin = (ymax - ymin) * 0.1  # 10% margin
                    if margin == 0:  # If min and max are the same
                        margin = ymax * 0.1 if ymax != 0 else 1  # Use 10% of value or 1 if value is 0
                    new_ymin = ymin - margin
                    new_ymax = ymax + margin
                    ax.set_ylim(new_ymin, new_ymax)
                
                # Adjust x-axis limits for scrolling effect
                if data_count >= MAX_POINTS:
                    ax.set_xlim(data_count - MAX_POINTS, data_count)
        
        except Exception as e:
            print(f"Error: {e}")
    
    return []  # Return empty list since blit is False

# Create animation
ani = animation.FuncAnimation(
    fig, 
    update, 
    init_func=init,
    interval=50,  # Update every 50ms
    blit=False  # Disable blit to allow axis updates
)

# Show plot
plt.show()

# Cleanup
ser.close()
