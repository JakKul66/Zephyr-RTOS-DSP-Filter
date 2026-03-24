@echo off
echo Starting STM32 DSP Simulation...
start "" renode -e "include @renode/start.resc; s"
timeout /t 3 /nobreak > nul
echo Launching Python Visualization...
python visualize_dsp.py

pause