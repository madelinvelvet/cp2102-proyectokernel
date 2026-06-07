import serial
import time

s = serial.Serial('/dev/ttyUSB0', 9600, timeout=0.2)

print("Monitor iniciado")

while True:
    s.reset_input_buffer()
    s.write(b'A')
    data = s.read(1)

    with open("/tmp/button_state", "w") as f:
        if data == b'A':
            f.write("button led\n")
            print("BUTTON LED")
        else:
            f.write("")
            print("VACIO")

    time.sleep(0.5)
