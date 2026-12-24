import time
import serial

PORT = "/dev/ttyUSB0"
N = 20

with serial.Serial(PORT, 115200, timeout=5) as s:
    s.reset_input_buffer()
    times = []
    while len(times) < N + 1:
        line = s.readline()
        now = time.monotonic()
        if b"Watchdog reset" in line:
            times.append(now)
            print(len(times) - 1, "of", N)
        else:
            times = [] # other line or timeout: start again

T = (times[-1] - times[0]) / N
print(f"T = {T * 1000:.1f} ms, f_LSI = {32832 / T:.0f} Hz")