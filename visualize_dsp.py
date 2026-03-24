import serial
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
import re

class DspVisualizer:
    """
    A real-time visualization tool for monitoring DSP filter performance
    within a Zephyr RTOS simulation environment (Renode).
    """
    def __init__(self, max_points=200):
        self.max_points = max_points
        self.raw_data = []
        self.filtered_data = []
        self.time_data = []
        self.current_time = 0
        
        # HIL Connectivity: PySerial utilizes a TCP socket to interface with 
        # the Renode UART peripheral.
        print("Establish connection: Waiting for Renode simulation (Port 4321)...")
        try:
            self.ser = serial.serial_for_url('socket://127.0.0.1:4321', timeout=0.1)
            print("Status: Connected to virtual processor via TCP Socket.")
        except Exception as e:
            print(f"Connection Error: Ensure Renode is running with ServerSocketTerminal. {e}")
            exit(1)

        # Plot Configuration
        self.fig, self.ax = plt.subplots(figsize=(12, 6))
        self.ax.set_title("Real-Time Signal Processing: STM32F4 (Zephyr RTOS)", fontsize=14)
        self.ax.set_ylabel("Amplitude (A/D Units)", fontsize=10)
        self.ax.set_xlabel("Sample Index", fontsize=10)
        
        self.raw_line, = self.ax.plot([], [], label='Raw Signal (Noisy)', color='#e74c3c', alpha=0.6, lw=1)
        self.filtered_line, = self.ax.plot([], [], label='Filtered Signal (Moving Average)', color='#2980b9', lw=2)
        
        self.ax.legend(loc='upper right')
        self.ax.set_xlim(0, self.max_points)
        self.ax.set_ylim(0, 10000)
        self.ax.grid(True, linestyle='--', alpha=0.7)

    def init_plot(self):
        """Initialize plot lines."""
        self.raw_line.set_data([], [])
        self.filtered_line.set_data([], [])
        return self.raw_line, self.filtered_line

    def update(self, frame):
        """
        Poll data from the virtual UART, parse telemetry strings using Regex,
        and update the visualization buffers.
        """
        try:
            while self.ser.in_waiting > 0:
                line = self.ser.readline().decode('utf-8', errors='ignore').strip()
                
                # RegEx pattern to match the Zephyr log output: "Raw X: XXXX | Filtered X: XXXX"
                match = re.search(r'Raw X:\s*(\d+)\s*\|\s*Filtered X:\s*(\d+)', line)
                if match:
                    raw_val = int(match.group(1))
                    filtered_val = int(match.group(2))
                    
                    self.current_time += 1
                    self.raw_data.append(raw_val)
                    self.filtered_data.append(filtered_val)
                    self.time_data.append(self.current_time)

                    # Maintain sliding window for the visualization
                    if len(self.raw_data) > self.max_points:
                        self.raw_data.pop(0)
                        self.filtered_data.pop(0)
                        self.time_data.pop(0)
                        self.ax.set_xlim(self.current_time - self.max_points, self.current_time)

                    self.raw_line.set_data(self.time_data, self.raw_data)
                    self.filtered_line.set_data(self.time_data, self.filtered_data)
        except Exception:
            # Handle transient communication drops gracefully
            pass 
            
        return self.raw_line, self.filtered_line

if __name__ == "__main__":
    visualizer = DspVisualizer(max_points=200)
    # Refresh rate: 50ms (20Hz) - Optimal for real-time human monitoring
    ani = FuncAnimation(visualizer.fig, visualizer.update, init_func=visualizer.init_plot, 
                        blit=True, interval=50, cache_frame_data=False)
    plt.tight_layout()
    plt.show()