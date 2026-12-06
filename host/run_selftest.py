import serial, time
s = serial.Serial("COM3", 115200, timeout=0.5, dsrdtr=False, rtscts=False)
s.dtr = True
s.rts = True
time.sleep(3)
s.write(b"s\n")
time.sleep(0.5)
buf = ""
end = time.time() + 10
while time.time() < end:
    chunk = s.read(256)
    if chunk:
        buf += chunk.decode("utf-8", errors="replace")
    time.sleep(0.1)
s.close()
print(buf.encode("ascii", "replace").decode("ascii"))