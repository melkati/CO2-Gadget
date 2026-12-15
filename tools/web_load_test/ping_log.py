"""Pings several hosts every 500 ms and logs the round-trip time, to tell a radio/network outage
(no ping answer) from a web server one.

python ping_log.py <seconds> <output.csv> <host> [host ...]      (Windows ping)
"""
import csv, datetime, re, subprocess, sys, threading, time

secs, out, hosts = int(sys.argv[1]), sys.argv[2], sys.argv[3:]
end = time.time() + secs
lock = threading.Lock()


def worker(host, w):
    while time.time() < end:
        t = datetime.datetime.now()
        r = subprocess.run(["ping", "-n", "1", "-w", "1500", host], capture_output=True, text=True, errors="replace")
        m = re.search(r"[=<](\d+) ?m", r.stdout) if "TTL" in r.stdout else None
        with lock:
            w.writerow([t.strftime("%H:%M:%S.%f")[:-3], host, m.group(1) if m else "lost"])
            f.flush()
        time.sleep(max(0, 0.5 - (datetime.datetime.now() - t).total_seconds()))


with open(out, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time", "host", "rtt_ms"])
    threads = [threading.Thread(target=worker, args=(h, w)) for h in hosts]
    [t.start() for t in threads]
    [t.join() for t in threads]
