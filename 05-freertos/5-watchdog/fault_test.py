import sys
import time
import serial

with serial.Serial("/dev/ttyUSB0", 115200, timeout=1) as s:
    time.sleep(1)
    s.reset_input_buffer()
    s.write(f"fault {sys.argv[1]}\n".encode())
    t0 = time.monotonic()
    t_msg = None
    while time.monotonic() - t0 < 5:
        line = s.readline().decode(errors="replace").strip()
        if not line:
            continue
        t = (time.monotonic() - t0) * 1000
        print(f"{t:6.0f} ms   {line}")
        if "CHECK-IN missing" in line and t_msg is None:
            t_msg = t
        if "Watchdog reset" in line:
            if t_msg is not None:
                print(f"message -> reset: {t - t_msg:.0f} ms")
            break
    else:
        print("No watchdog reset within 5 s")