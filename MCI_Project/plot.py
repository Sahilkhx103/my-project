import serial
import matplotlib.pyplot as plt
from drawnow import *

# === Setup Serial ===
import sys

port = sys.argv[1] if len(sys.argv) > 1 else "COM4"
imuData = serial.Serial(port, 115200, timeout=0.2)
imuData.reset_input_buffer()  # Discard stale bytes buffered before launch
plt.ion()

accAngles = []
filteredAngles = []

pidOutputs = []
time_s = []
cnt = 0.0
dt = 0.05  # Matches 20 Hz UART transmission rate in main.c (200 Hz / 10)

# === Plotting Function ===
def makeFig():
    plt.clf()
    plt.title('Live Self-Balancing Telemetry')
    plt.grid(True)
    plt.xlabel('Time (s)')
    plt.ylabel('Angle (deg) / PID Output (%)')
    plt.ylim(-120, 120)
    plt.plot(time_s, accAngles, 'r.-', label='Raw Accel Angle (deg)')
    plt.plot(time_s, filteredAngles, 'g-', linewidth=2, label='Filtered Tilt Angle (deg)')
    plt.plot(time_s, pidOutputs, 'b-', linewidth=1.5, label='PID Motor Output (%)')
    plt.legend(loc='upper left')

# === Main Loop ===
while True:
    while imuData.in_waiting == 0:
        pass

    try:
        updated = False
        # Drain every line currently waiting in the serial buffer
        while imuData.in_waiting > 0:
            line = imuData.readline().decode('utf-8', errors='ignore').strip()
            values = line.split(',')

            if len(values) == 3:
                accAngles.append(float(values[0]))
                filteredAngles.append(float(values[1]))
                pidOutputs.append(float(values[2]))
                time_s.append(cnt)
                cnt += dt
                updated = True

                if len(accAngles) > 200:
                    accAngles.pop(0)
                    filteredAngles.pop(0)
                    pidOutputs.pop(0)
                    time_s.pop(0)

        # Redraw only once after catching up to the latest sample
        if updated:
            drawnow(makeFig)
            plt.pause(0.001)

    except Exception as e:
        print("Error:", e)