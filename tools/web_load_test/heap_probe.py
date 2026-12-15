"""Requests each path alone and prints the free heap / largest free block before and after it.

python heap_probe.py <host> [path ...] [--settle <seconds>]
"""
import sys, time, datetime
import requests

args = sys.argv[1:]
settle = 4.0
if "--settle" in args:
    i = args.index("--settle"); settle = float(args[i + 1]); del args[i:i + 2]
HOST = args[0]
PATHS = args[1:] or ["/getVersion", "/getLiveData", "/getFeaturesAsJson", "/status", "/getActualSettingsAsJson",
                     "/style.css", "/status.js", "/status.html", "/preferences.html", "/preferences.js"]


def get(path, tries=5):
    for _ in range(tries):
        try:
            r = requests.get(f"http://{HOST}{path}", timeout=10)  # new connection each time
            if r.status_code != 503:
                return r
        except requests.exceptions.RequestException as e:
            print(f"   {path}: {type(e).__name__}", flush=True)
        time.sleep(1)
    raise SystemExit(f"{path}: no answer after {tries} tries")


def heap():
    d = get("/getLiveData").json()
    low.append(d["minFreeHeap"])
    loop_ms.append(d.get("loopMaxMs", 0))
    return d["freeHeap"], d["maxAllocHeap"]


low, loop_ms = [], []  # minimum free heap since boot and max loop time, one per reading
f, b = heap()
print(f"{datetime.datetime.now():%H:%M:%S} {'(start)':<28} {'':>6}        free {f:>6}  largest {b:>6}", flush=True)
for p in PATHS:
    r = get(p)
    f1, b1 = heap()          # right after the response
    time.sleep(settle)
    f2, b2 = heap()          # once the connection is gone
    print(f"{datetime.datetime.now():%H:%M:%S} {p:<28} {len(r.content):>6} B  after {f1:>6}/{b1:>6}  settled {f2:>6}/{b2:>6}  "
          f"change {f2 - f:+6}/{b2 - b:+6}  min since boot {low[-1]:>6}  loop max {loop_ms[-1]:>4} ms", flush=True)
    f, b = f2, b2
