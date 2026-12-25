"""End-to-end REST test. Start cers_server with a throwaway data file, then run: python scripts/smoke_test.py"""
import json, sys, urllib.request, urllib.error
BASE = sys.argv[1] if len(sys.argv) > 1 else "http://127.0.0.1:8080"
failed = 0
def call(method, path, body=None, ctype="application/json"):
    data = None if body is None else (body if isinstance(body, bytes) else json.dumps(body).encode())
    req = urllib.request.Request(BASE + "/api" + path, data=data, method=method)
    if method != "GET": req.add_header("Content-Type", ctype)
    try:
        with urllib.request.urlopen(req, timeout=60) as r: return r.status, json.loads(r.read() or "null")
    except urllib.error.HTTPError as e:
        text = e.read(); return e.code, json.loads(text) if text else None
def check(name, method, path, expect, body=None, **kw):
    global failed
    status, data = call(method, path, body, **kw)
    ok = status == expect
    failed += not ok
    print(("PASS" if ok else "FAIL"), method, path, status, name, "" if ok else data)
    return data

check("reset", "POST", "/reset", 200, {"confirm": "RESET", "junctions": 100})
for p in ["health", "dashboard", "junctions", "roads", "incidents", "queue", "hierarchy", "ambulances", "avl", "events", "performance"]:
    check("read", "GET", "/" + p, 200)
check("create", "POST", "/incidents", 201, {"id": 500, "type": "Fire", "description": "t", "severity": 5, "junction": 55})
check("duplicate", "POST", "/incidents", 409, {"id": 500, "type": "Fire", "description": "t", "severity": 5, "junction": 55})
check("bad severity", "POST", "/incidents", 400, {"type": "Fire", "description": "", "severity": 8, "junction": 1})
check("wrong type", "POST", "/incidents", 400, {"type": "Fire", "description": "", "severity": "5", "junction": 1})
check("bad JSON", "POST", "/incidents", 400, b"{oops")
check("not JSON content", "POST", "/incidents", 415, b"x", ctype="text/plain")
check("get one", "GET", "/incidents/500", 200)
check("missing", "GET", "/incidents/999", 404)
check("range", "GET", "/incidents?from=500&to=500", 200)
check("update", "PUT", "/incidents/500", 200, {"type": "Fire", "description": "u", "severity": 4, "junction": 55})
check("burst", "POST", "/incidents/burst", 201, {"count": 6})
check("age", "POST", "/queue/advance", 200, {"minutes": 90})
check("nearest", "GET", "/ambulances/nearest?junction=55", 200)
d = check("dispatch one", "POST", "/dispatch", 200, {"incidentId": 500})
check("road closure with active route", "POST", "/roads/%d" % 0, 200, {"closed": True})
check("traffic", "POST", "/roads/1", 200, {"traffic": 2})
check("time", "POST", "/roads/2", 200, {"baseMinutes": 4.5})
check("bad traffic", "POST", "/roads/1", 400, {"traffic": 7})
check("no road", "POST", "/roads/99999", 404, {"closed": True})
check("complete", "POST", "/incidents/500/complete", 200)
check("delete", "DELETE", "/incidents/500", 200)
check("dispatch next", "POST", "/dispatch", 200)
check("dispatch all", "POST", "/dispatch/all", 200)
check("add ambulance", "POST", "/ambulances", 201, {"id": 20, "junction": 3, "callsign": "Test"})
check("move/busy", "PUT", "/ambulances/20", 200, {"junction": 4, "onDuty": False})
check("assign busy", "POST", "/assign", 409, {"ambulanceId": 20, "incidentId": 1})
check("remove", "DELETE", "/ambulances/20", 200)
check("add area", "POST", "/hierarchy", 201, {"parent": "City", "name": "Port"})
check("add sector", "POST", "/hierarchy", 201, {"parent": "Port", "name": "Quay"})
check("move junction", "POST", "/hierarchy/move", 200, {"junction": 5, "sector": "Quay"})
check("area report", "GET", "/hierarchy/search?name=Port", 200)
r = check("compare", "POST", "/route", 200, {"from": 0, "to": 99})
assert abs(r[0]["minutes"] - r[1]["minutes"]) < 1e-9, "Dijkstra and A* disagree"
for a in ["dijkstra", "astar"]: check(a, "POST", "/route/" + a, 200, {"from": 0, "to": 99})
for a in ["bfs", "dfs"]: check(a, "POST", "/graph/" + a, 200, {"start": 0})
check("scc", "POST", "/graph/scc", 200)
for a in ["prim", "kruskal"]: check(a, "POST", "/mst/" + a, 200)
p = check("benchmarks", "POST", "/performance/run", 200)
assert p["status"] == "complete"
check("reset again", "POST", "/reset", 200, {"confirm": "RESET", "junctions": 100})
print("FAILED:" if failed else "ALL REST CHECKS PASSED", failed or "")
sys.exit(1 if failed else 0)
