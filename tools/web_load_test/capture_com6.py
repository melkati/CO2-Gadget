import sys, time, datetime, serial

port, baud, secs, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
s = serial.Serial()
s.port, s.baudrate, s.timeout = port, baud, 0.5
s.dtr = False  # do not reset the ESP32 on open
s.rts = False
s.open()
if "--reset" in sys.argv:  # pulse EN via RTS (normal boot, DTR stays low)
    s.rts = True; time.sleep(0.2); s.rts = False
end = time.time() + secs
buf = b""
with open(out, "w", encoding="utf-8", errors="replace") as f:
    f.write(f"# capture {port}@{baud} start {datetime.datetime.now().isoformat()}\n")
    while time.time() < end:
        buf += s.read(4096)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            ts = datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3]
            f.write(f"{ts} {line.decode('utf-8', 'replace').rstrip()}\n")
            f.flush()
    f.write(f"# end {datetime.datetime.now().isoformat()}\n")
s.close()
