"""Mimics N status.html tabs hitting the CO2 Gadget.

Per tab, on open (DOMContentLoaded + window.onload):
  /status.html, /style.css, /status.js, /status, /getVersion,
  /getCaptivePortalStatusAsJson, /getFeaturesAsJson, + the 4 sensor reads
Every 5 s per tab (three independent setIntervals, fired together):
  /readBatteryVoltage /getFreeHeap /getMinFreeHeap /readCO2 /readTemperature /readHumidity  (5 s timeout)
  /getCaptivePortalStatusAsJson (6 s)   /pingServer (3 s)
Browser behaviour emulated: max 6 concurrent connections per host shared by all tabs;
timeout counts from the moment fetch() is called (queue time included).
"""
import csv, sys, time, threading, datetime, queue
from concurrent.futures import ThreadPoolExecutor
import random
import requests
RETRY_503 = "--live" in sys.argv  # the fixed web UI retries 503 responses
stop_load = threading.Event()

HOST = sys.argv[1]
OUT = sys.argv[2]
PHASES = [tuple(map(int, x.split(":"))) for x in (sys.argv[3] if len(sys.argv) > 3 and not sys.argv[3].startswith("-") else "0:60,1:120,2:120,3:120,5:120,0:60").split(",")]  # tabs:seconds
NO_ONLOAD = "--no-onload" in sys.argv
HEAP_STOP = 14000  # firmware now rejects below 20000; stop only near the old crash level (~13 KB)
heap_low = threading.Event()
last_heap = [None]
last_live = {}  # last /getLiveData answer
etags = {}  # shared browser cache: path -> ETag (sent back as If-None-Match)
PERIODIC = [("/readBatteryVoltage", 5), ("/getFreeHeap", 5), ("/getMinFreeHeap", 5), ("/readCO2", 5),
            ("/readTemperature", 5), ("/readHumidity", 5), ("/getCaptivePortalStatusAsJson", 6),
            ("/pingServer", 3)]
ONLOAD = [("/status.html", 10), ("/style.css", 10), ("/status.js", 10), ("/status", 8), ("/getVersion", 8),
          ("/getCaptivePortalStatusAsJson", 6), ("/getFeaturesAsJson", 8), ("/readBatteryVoltage", 5),
          ("/readCO2", 5), ("/readTemperature", 5), ("/readHumidity", 5)]
if "--live" in sys.argv:  # status.js with /getLiveData (fix/web-burst-heap-guard)
    PERIODIC = [("/getLiveData", 5)]
    ONLOAD = [("/status.html", 10), ("/style.css", 10), ("/status.js", 10), ("/status", 8), ("/getVersion", 8),
              ("/getFeaturesAsJson", 8), ("/getLiveData", 5)]
DEAD_SECS = 20  # no successful response at all for this long -> device considered unresponsive

pool = ThreadPoolExecutor(max_workers=6)  # Chrome: 6 connections per host
local = threading.local()
rows = queue.Queue()
last_ok = time.time()
stop = threading.Event()
unresponsive = threading.Event()


def session():
    if not hasattr(local, "s"):
        local.s = requests.Session()
    return local.s


def do(tab, phase, path, timeout, submitted, busy_retries=3):
    global last_ok
    start = time.time()
    queued = start - submitted
    remaining = timeout - queued
    status, err, size = "", "", 0
    if remaining <= 0:
        err = "timeout_in_queue"
    else:
        try:
            hdrs = {"If-None-Match": etags[path]} if path in etags else {}
            r = session().get(f"http://{HOST}{path}", timeout=(remaining, remaining), headers=hdrs)
            if r.status_code == 200 and "ETag" in r.headers:
                etags[path] = r.headers["ETag"]
            status, size = r.status_code, len(r.content)
            if path in ("/getFreeHeap", "/getLiveData") and r.ok:
                try:
                    last_heap[0] = int(r.text) if path == "/getFreeHeap" else int(last_live.update(r.json()) or last_live["freeHeap"])
                    if last_heap[0] < HEAP_STOP:
                        heap_low.set()
                except ValueError:
                    pass
            if r.status_code == 503 and busy_retries > 0 and RETRY_503 and not stop_load.is_set():
                # like fetchWithTimeout(): retry after 0.5-1.5 s with a fresh timeout, connection released meanwhile
                err = "busy_retry"
                threading.Timer(0.5 + random.random(), lambda: pool.submit(
                    do, tab, phase, path, timeout, time.time(), busy_retries - 1)).start()
            elif time.time() - submitted > timeout:
                err = "timeout_total"
            elif r.ok or r.status_code == 304:
                last_ok = time.time()
        except requests.exceptions.Timeout:
            err = "timeout"
        except Exception as e:  # connection reset/refused etc.
            err = type(e).__name__
    end = time.time()
    rows.put([datetime.datetime.fromtimestamp(submitted).strftime("%H:%M:%S.%f")[:-3], phase, tab, path,
              round(queued * 1000), round((end - start) * 1000), round((end - submitted) * 1000),
              status, size, err, last_heap[0] if path in ("/getFreeHeap", "/getLiveData") else "",
              *((last_live.get(k, "") for k in ("maxAllocHeap", "minFreeHeap", "loopMaxMs")) if path == "/getLiveData" and status == 200 else ("", "", ""))])


def fire(tab, phase, reqs):
    t = time.time()
    for path, to in reqs:
        pool.submit(do, tab, phase, path, to, t)


def writer():
    with open(OUT, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["submitted", "phase_tabs", "tab", "path", "queue_ms", "net_ms", "total_ms", "status", "bytes", "error", "heap", "largest_block", "min_heap", "loop_max_ms"])
        while not (stop.is_set() and rows.empty()):
            try:
                w.writerow(rows.get(timeout=0.5)); f.flush()
            except queue.Empty:
                pass


def log(msg):
    print(datetime.datetime.now().strftime("%H:%M:%S"), msg, flush=True)


wt = threading.Thread(target=writer); wt.start()
try:
    for tabs, secs in PHASES:
        log(f"PHASE {tabs} tabs for {secs}s")
        t0 = time.time()
        offsets = [i * 5.0 / max(tabs, 1) for i in range(tabs)]  # tabs not in sync
        next_tick = [t0 + o for o in offsets]
        opened = [False] * tabs
        while time.time() - t0 < secs:
            now = time.time()
            for i in range(tabs):
                if not opened[i] and now >= next_tick[i]:
                    opened[i] = True
                    if not NO_ONLOAD:
                        fire(i, tabs, ONLOAD)
                elif opened[i] and now >= next_tick[i] + 5:
                    next_tick[i] += 5
                    fire(i, tabs, PERIODIC)
            if heap_low.is_set():
                break
            if tabs and now - last_ok > DEAD_SECS and now - t0 > DEAD_SECS:
                unresponsive.set()
                break
            time.sleep(0.05)
        if heap_low.is_set():
            log(f"HEAP GUARD: free heap {last_heap[0]} < {HEAP_STOP} during {tabs}-tab phase. Load stopped.")
            break
        if unresponsive.is_set():
            log(f"UNRESPONSIVE: no OK response for {DEAD_SECS}s during {tabs}-tab phase. Load stopped.")
            break
    stop_load.set(); time.sleep(2)
    pool.shutdown(wait=True, cancel_futures=True)
    if unresponsive.is_set():
        # light recovery probe: one /pingServer every 10 s for 2 min
        for _ in range(12):
            try:
                r = requests.get(f"http://{HOST}/pingServer", timeout=3)
                log(f"probe /pingServer -> {r.status_code}")
            except Exception as e:
                log(f"probe /pingServer -> {type(e).__name__}")
            time.sleep(10)
finally:
    stop.set(); wt.join()
    log("DONE")
