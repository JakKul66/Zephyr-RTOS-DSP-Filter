# Zephyr RTOS: Real-Time DSP Signal Filtering & Renode HIL Simulation

This project demonstrates a production-grade approach to **Digital Signal Processing (DSP)** within a **Zephyr RTOS** environment. It features a multithreaded architecture, a custom-optimized Moving Average filter, and a **Hardware-in-the-Loop (HIL)** telemetry bridge for real-time visualization.

## 🌟 Project Highlights
* **Optimized DSP:** Implementation of a Moving Average filter using a circular buffer and running sum to minimize CPU overhead.
* **RTOS Architecture:** Decoupled Producer (Sensor Mock) and Consumer (DSP Engine) threads using thread-safe **Message Queues** (`k_msgq`).
* **HIL Simulation:** A seamless bridge between the virtual STM32F4 processor (Renode) and an external analysis tool (Python) via TCP Sockets.
* **One-Click Demo:** Fully automated simulation environment using Renode scripts and Batch automation.

## 🧮 The Mathematics
The system implements a Moving Average filter with a window size of $N=5$. The output $y[n]$ is calculated as:
$$y[n] = \frac{1}{N} \sum_{i=0}^{N-1} x[n-i]$$
To optimize performance for embedded targets, the sum is updated incrementally:
$$Sum = Sum_{prev} - x[n-N] + x[n]$$

## 🚀 Quick Start (One-Click Demo)
If you have Zephyr, Renode, and Python installed:
1. Clone the repository.
2. Build the project: `west build -b stm32f4_disco`.
3. Run **`run_demo.bat`**.

This will automatically launch the Renode simulation, start the processor, and open the real-time Python plot showing the raw vs. filtered signal.

## 🛠️ Repository Structure
- `src/main.c`: Core RTOS logic and DSP implementation.
- `renode/start.resc`: Renode automation script.
- `visualize_dsp.py`: Python-based real-time plotter.
- `run_demo.bat`: Automation script for demonstration.
- `app.overlay`: Device Tree definitions for the virtual hardware.