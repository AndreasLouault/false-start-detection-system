"""
Serial Data Logger for False Start Detection System
--------------------------------------------------
This script communicates with an Arduino over Serial,
handles tare and calibration commands, and records
force data in real time to a CSV file.

Requirements:
- Python 3.x
- pyserial
"""

import serial
import time
import csv

# ---------- Configuration ----------
SERIAL_PORT = "COM3"      # Change to your port (e.g. "/dev/ttyUSB0" or "/dev/ttyACM0")
BAUD_RATE = 115200
OUTPUT_FILE = "force_data.csv"

# ---------- Serial connection ----------
ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
time.sleep(2)  # Allow Arduino to reset

print("Connected to Arduino.")

# ---------- Helper functions ----------
def send_command(cmd):
    ser.write(cmd.encode())
    time.sleep(0.1)

def read_serial_lines(duration=2):
    start = time.time()
    while time.time() - start < duration:
        if ser.in_waiting:
            print(ser.readline().decode().strip())

# ---------- Tare ----------
input("Press ENTER to tare (no load on sensor)...")
send_command('T')
read_serial_lines()

# ---------- Calibration ----------
cal_weight = input("Enter calibration weight (grams): ")
send_command('C')
time.sleep(0.5)
ser.write((cal_weight + '\n').encode())
read_serial_lines()

# ---------- Start recording ----------
input("Press ENTER to start recording...")
send_command('S')

print("Recording... Press CTRL+C to stop.")

# ---------- Data logging ----------
with open(OUTPUT_FILE, mode='w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(["Time_ms", "Force_g"])

    try:
        while True:
            if ser.in_waiting:
                line = ser.readline().decode().strip()
                print(line)

                if "," in line:
                    time_ms, force = line.split(",")
                    writer.writerow([time_ms, force])

    except KeyboardInterrupt:
        print("\nStopping recording...")

# ---------- Stop Arduino recording ----------
send_command('Q')
ser.close()

print(f"Data saved to {OUTPUT_FILE}")
