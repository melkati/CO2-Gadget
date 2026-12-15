import csv, sys, collections, statistics as st


def pct(v, p):
    v = sorted(v)
    return v[min(len(v) - 1, int(round(p / 100 * (len(v) - 1))))] if v else 0


rows = list(csv.DictReader(open(sys.argv[1])))
ph = collections.OrderedDict()
for x in rows:
    ph.setdefault(x["phase_tabs"], []).append(x)

print("tabs   n   ok  err  p50  p95   max  queue_p95  errors")
for k, v in ph.items():
    t = [int(x["total_ms"]) for x in v]
    q = [int(x["queue_ms"]) for x in v]
    errs = collections.Counter(x["error"] or f"http{x['status']}" for x in v if (x["error"] and x["error"] != "busy_retry") or (not x["error"] and x["status"] not in ("200", "304")))
    print(f"{k:>4} {len(v):>4} {len(v)-sum(errs.values()):>4} {sum(errs.values()):>4} {pct(t,50):>5} {pct(t,95):>5} {max(t):>6} {pct(q,95):>8}   {dict(errs)}")

if "-p" in sys.argv:
    print("\nper path (tabs, path, n, err, p50, p95, max net_ms)")
    for k, v in ph.items():
        pp = collections.defaultdict(list)
        for x in v:
            pp[x["path"]].append(x)
        for p, w in sorted(pp.items()):
            n = [int(x["net_ms"]) for x in w]
            e = sum(1 for x in w if (x["error"] and x["error"] != "busy_retry") or (not x["error"] and x["status"] not in ("200", "304")))
            print(f"{k:>3} {p:<32} {len(w):>4} {e:>3} {pct(n,50):>5} {pct(n,95):>5} {max(n):>6}")

if "-t" in sys.argv:
    print("\n10 s buckets (start, tabs, n, err, p50, max)")
    b = collections.OrderedDict()
    for x in rows:
        key = x["submitted"][:7] + "0"
        b.setdefault((key, x["phase_tabs"]), []).append(x)
    for (key, k), v in b.items():
        t = [int(x["total_ms"]) for x in v]
        e = sum(1 for x in v if (x["error"] and x["error"] != "busy_retry") or (not x["error"] and x["status"] not in ("200", "304")))
        print(f"{key} {k:>2} {len(v):>4} {e:>3} {pct(t,50):>5} {max(t):>6}")
