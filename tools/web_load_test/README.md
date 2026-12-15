# Web load test

Scripts to reproduce the load of several `status.html` tabs on a real device while capturing its serial log.
They need Python 3 with `requests` and `pyserial` (the PlatformIO Python has both:
`%USERPROFILE%\.platformio\penv\Scripts\python.exe`).

## load_status.py

```
python load_status.py <host> <output.csv> "<tabs>:<seconds>,..." [--live] [--no-onload]
```

Emulates browser tabs: 6 connections per host, staggered tabs, page load followed by a poll every 5 s.

- `--live`: current web UI (one `/getLiveData` per poll, 503 responses retried). Without it, the old UI
  (8 requests per poll).
- `--no-onload`: skip the page load, poll only.

Example, 10 minutes with 2 tabs: `python load_status.py 192.168.1.50 out.csv "2:600" --live`

It stops by itself if the free heap drops below 14 KB or nothing is answered for 20 s, then probes
`/pingServer` for 2 minutes to see whether the device recovers.

## analyze.py

```
python analyze.py <output.csv> [-p] [-t]
```

Latency percentiles and errors per phase; `-p` adds a breakdown per path and `-t` one per 10 s.

## capture_com6.py

```
python capture_com6.py <port> <baud> <seconds> <output.log> [--reset]
```

Timestamped serial capture. DTR/RTS stay low so that opening the port does not reset the board; `--reset`
restarts it on purpose.

Logs contain the SSID, MAC and local IP addresses: check them before sharing.

## heap_probe.py

```
python heap_probe.py <host> [path ...] [--settle <seconds>]
```

Requests each path alone and prints the free heap, largest free block, minimum since boot and max loop time
before and after it. Needs a firmware with `/getLiveData`.

## ping_log.py

```
python ping_log.py <seconds> <output.csv> <host> [host ...]
```

Pings every 500 ms (Windows `ping`). Run it next to a load test against the device and the router: if only
the device stops answering, the problem is its radio or network stack, not the web server.
