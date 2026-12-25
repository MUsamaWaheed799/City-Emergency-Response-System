---
title: "City Emergency Response System: design and final report"
subtitle: "Data Structures and Algorithms, Complex Computing Problem"
---

Group members (fill in): 1. ______  2. ______  3. ______

# 1. Problem analysis
Ambulances are sent by hand, so urgent calls can wait behind minor ones, and drivers lose time on blocked roads. The system must record calls, choose which to serve, assign an ambulance, find a fast route, and keep working while roads change and calls arrive together.

**Objectives:** (1) model the city as a weighted graph; (2) store incidents in a balanced tree; (3) serve by severity and waiting time with no indefinite wait; (4) report by city, zone, sector; (5) dispatch the nearest ambulance on a fastest route; (6) recalculate when roads change; (7) detect unreachable areas; (8) design a minimum-cost backup radio network.

**Conflicting requirements:** urgent against long-waiting calls (handled by aging); speed against memory (adjacency lists, no all-pairs table); fresh answers against reuse (routes are recomputed after each road change).

# 2. Assumptions and justification

| Assumption | Why |
|---|---|
| The city is synthetic: a grid with one diagonal per block, 100 junctions, 261 roads, 54 one-way | Meets the minimum size, is reproducible and scales to 10,000 |
| Grid streets are two-way, one-way roads are diagonals | The default city is strongly connected; closures create disconnections |
| A two-way road is one record; closure and traffic apply to both directions | Matches "road closed"; directional closure is a limitation |
| Weight is travel time = base time × traffic factor (1, 1.5, 2.5) | Drivers need time, not distance; factors are illustrative, not measured |
| Severity is an integer 1 to 5 set by a human operator | The system does not judge medical condition |
| Score = 100 × severity + 5 × whole minutes waiting | See section 5 |
| "Nearest" means least travel time from ambulance to incident | Distance ignores traffic and one-way roads |
| An ambulance stays at its recorded junction until the call is completed, then moves to the incident junction | No GPS feed exists, so routes are recalculated from the recorded junction |
| A call is not taken away from an ambulance already assigned (no pre-emption) | Avoids abandoning patients; a dispatcher can delete or reassign |
| One backend process handles requests under one lock | Simple and consistent for simultaneous calls; limits throughput |
| Radio links follow road corridors, cost = length in km, unaffected by closures | A simple proxy for possible links; no terrain or range data |

# 3. Architecture

React console → HTTP/JSON on 127.0.0.1 → REST routes (`Api.cpp`, translation only) → `EmergencySystem` service (rules) → data structures and graph algorithms → JSON file (`Storage.cpp`, written to a temporary file and then renamed).

![Class diagram](class_diagram.png)

# 4. Data structures, with alternatives

| Need | Chosen | Alternatives and why not |
|---|---|---|
| Incident records | AVL tree | Hash table has no ordered range listing. Red-black does fewer rotations on updates but is longer to implement; AVL is shorter in height, which favours search |
| Next call | Array binary max-heap | Sorted list inserts in O(n); scanning all calls is O(n) per dispatch |
| Road network | Adjacency lists | A matrix for 10,000 junctions needs 100 million cells for about 30,000 roads |
| City areas | General tree | A flat table needs repeated filtering to total each level |
| Route search | Dijkstra and A* | Bellman-Ford is O(VE); it is used only in tests as a reference. Negative weights cannot occur |
| Unreachability | BFS (DFS also offered) | Both O(V+E) |
| One-way connectivity | Iterative Tarjan | Kosaraju needs two passes and the reversed graph |
| Backup network | Prim and Kruskal | Both give the same total cost, which cross-checks them |

`std::vector` is used as an array and `std::unique_ptr` for ownership. Trees, heaps, union-find, merge sort and every graph algorithm are written by hand. Library `std::sort` appears only in tests to check results.

# 5. Priority, aging and waiting

$$score = 100 \times severity + 5 \times minutes\ waiting$$

Twenty minutes of waiting is worth one severity level. Ties go to the earlier call, then the lower ID.

**Bounded overtaking.** Let call A arrive at time 0 and call B at time d. At any later moment, score(A) − score(B) = 100 × (sA − sB) + 5d (ignoring whole-minute rounding). The smallest possible value of the first term is −400, so for d > 80 minutes A always outranks B. Only calls arriving within about 80 minutes can ever pass A, a finite number. So A reaches the top **provided ambulances keep becoming free and its junction is reachable**. If it is unreachable it stays queued, is skipped, and is offered again at the next dispatch.

**Trade-off.** After long waits, a minor call can outrank a new critical one (severity 1 waiting 81 minutes beats a new severity 5). This is what "no call waits indefinitely" costs under a single linear score. A real service would use protected categories and human review.

# 6. Pseudocode

```
AVL_INSERT(node, x):
  if node = null: return new node(x)
  if x.id < node.id: node.left = AVL_INSERT(node.left, x)
  else if x.id > node.id: node.right = AVL_INSERT(node.right, x)
  else reject duplicate
  return BALANCE(node)
BALANCE(n): update height; b = h(left) - h(right)
  if b > 1:  if left is right-heavy, rotate left child left;  rotate n right
  if b < -1: if right is left-heavy, rotate right child right; rotate n left
AVL_DELETE: BST delete (copy in-order successor when two children), then BALANCE on the way up
RANGE(n, lo, hi): visit left only if lo < n.id, output n if inside, visit right only if hi > n.id

PUSH(e): append e; while e beats parent: swap
POP(): top = a[0]; a[0] = last; remove last; sift down
AGE(now): recompute every score; for i = n/2-1 down to 0: sift down

DISPATCH_NEXT():
  AGE(now)
  while a unit is free and heap not empty:
     e = POP(); t = REVERSE_DIJKSTRA(e.junction)
     if no free unit has finite t: put e aside; continue
     assign unit with least t; route = A*(unit, e.junction); stop
  push all set-aside calls back

SEARCH(s, t, h):              # Dijkstra: h = 0.  A*: h = straight_km / fastest_km_per_min
  g[s] = 0; Q = {(0, s)}
  while Q not empty:
     u = pop minimum; skip if done; mark done; if u = t: stop
     for each open arc u->v: if g[u] + w < g[v]: g[v] = g[u] + w; parent[v] = u; push (g[v] + h(v), v)
  follow parents from t

ON_ROAD_CHANGE(road):
  apply change
  for each busy ambulance: route = A*(location, destination)
     if no route: return incident to queue (arrival time kept); try another free unit

BFS(s): queue = [s]; take in order; append unseen neighbours over open roads
DFS(s): stack = [s]; pop; if unseen: record it, push neighbours
TARJAN: give each vertex index and low-link; keep vertices on a stack;
        low[u] = min over tree children's low and on-stack neighbours' index;
        if low[u] = index[u]: pop one component   (an explicit call stack replaces recursion)
KRUSKAL: merge-sort links by cost; take a link if FIND(a) != FIND(b); UNION
PRIM: from each unvisited vertex, repeatedly add the cheapest link leaving the tree (min-heap)
AREA_REPORT(node): own count (if junction) + sum of AREA_REPORT(children)
```

The A* heuristic never overestimates: no road is shorter than the straight line, and no road is faster than the fastest speed recorded. The triangle inequality makes it consistent, so finished vertices need not be reopened.

# 7. Complexity
V junctions, E roads, n incidents, a ambulances, N hierarchy nodes.

| Operation | Time (worst case) | Extra space |
|---|---|---|
| AVL insert, delete, search | O(log n) | O(log n) recursion; tree O(n) |
| AVL range with k results | O(log n + k) | O(k) |
| Heap insert, extract | O(log n) | O(1); heap O(n) |
| Heap remove or update by ID | O(n) to find + O(log n) | O(1) |
| Aging (rescore and heapify) | O(n) | O(1) |
| Dijkstra, A*, reverse Dijkstra | O((V+E) log E) | O(V+E) |
| Dispatch next, k unreachable calls skipped | O(n + (k+1)((V+E) log E + a log a)) | O(V+E) |
| Recalculate after road change | O(a (V+E) log E) | O(V+E) |
| BFS, DFS, Tarjan | O(V+E) | O(V+E) for DFS, O(V) otherwise |
| Kruskal | O(E log E) | O(V+E) |
| Prim (lazy heap) | O((V+E) log E) | O(V+E) |
| Area report | O(N + n) | O(N) |
| Add area (name search) | O(N) | O(depth) |
| Ambulance lookup | O(a) | O(1) |

# 8. Test plan and test cases
Levels: C++ unit tests (`backend/tests/tests.cpp`), REST tests (`scripts/smoke_test.py`), a browser walk-through of all screens, sanitizer run, and benchmarks.

| ID | Case | Expected result | Result |
|---|---|---|---|
| T1 | LL, RR, LR, RL insertions | height 2, middle key at root | Pass |
| T2 | 1000 ordered inserts, 500 deletes | balanced, height ≤ 14 | Pass |
| T3 | Duplicate incident ID | rejected (409) | Pass |
| T4 | Range inside and outside the keys | 11 records; empty | Pass |
| T5 | Extraction order and empty heap | severity then arrival | Pass |
| T6 | Severity 1 waiting 81 min vs new severity 5 | older call first | Pass |
| T7 | Directed against undirected roads | reverse of one-way not allowed | Pass |
| T8 | Dijkstra and A* against Bellman-Ford | equal times | Pass |
| T9 | Disconnected and empty graphs | not found, empty results | Pass |
| T10 | SCC on a small one-way graph | {0}, {1,2}, {3} | Pass |
| T11 | Prim against Kruskal | same cost, 99 links | Pass |
| T12 | Close road on an active route | new route | Pass |
| T13 | Isolate a destination | incident requeued, not lost | Pass |
| T14 | Busy ambulance assigned again | rejected | Pass |
| T15 | Save, reload, corrupt file | same records; error reported | Pass |
| T16 | Invalid severity, junction, JSON, content type | 400 or 415 | Pass |
| T17 | 100 simultaneous calls | 100 unique IDs | Pass |

Unit run: 1564 of 1564 checks passed on Linux. Execution on Windows has not been verified by the preparer; record your own result here: ______.

# 9. Performance results
**Conditions:** Linux container, 1 CPU (Intel Xeon 2.10 GHz), 3 GB RAM, g++ 13.3, Release build, mean of 10 runs. These are not Windows results; rerun `scripts\bench.ps1` on the demonstration PC.

| Operation (mean of 10 runs, ms) | 100 | 1,000 | 10,000 |
|---|---|---|---|
| Graph creation | 0.0482 | 0.4756 | 4.8603 |
| AVL insert (n records) | 0.0068 | 0.0749 | 1.1200 |
| AVL search (n records) | 0.0006 | 0.0133 | 0.1685 |
| Heap push + pop (n records) | 0.0040 | 0.0606 | 1.1314 |
| Dijkstra | 0.0044 | 0.0874 | 1.5108 |
| A* | 0.0073 | 0.0713 | 1.7658 |
| BFS | 0.0011 | 0.0133 | 0.2340 |
| DFS | 0.0017 | 0.0162 | 0.1787 |
| Tarjan SCC | 0.0044 | 0.0389 | 0.3900 |
| Prim MST | 0.0204 | 0.4271 | 4.2898 |
| Kruskal MST | 0.0077 | 0.1494 | 1.8550 |
| Dispatch decision | 0.0116 | 0.1124 | 1.5496 |


The dispatch decision (500 pending calls, 55 ambulances; age, extract, search, route, assign) is far below the 1 second limit at 10,000 junctions. Through HTTP with 5 ambulances, including the save to disk, one dispatch at 10,000 junctions took about 46 to 48 ms.

![Routing and dispatch](perf_routing.png){width=5.8in}

![Traversal and connectivity](perf_traversal.png){width=5.8in}

![Spanning trees and graph creation](perf_spanning.png){width=5.8in}

![Trees and heap](perf_structures.png){width=5.8in}

**Dijkstra against A*.** From the first to the last junction, A* explored 59 of 100, 390 of 940 and 6,366 of 10,000 vertices compared with Dijkstra. Both returned optimal times. Fewer vertices did not always mean less time: A* computes a trigonometric distance per relaxation, so it was slower at 100 and 10,000 and faster at 1,000. Sub-millisecond timings are noisy.

**Analysis.** Time grows roughly in line with V+E for traversal and V log V for heap-based methods. Prim is slower than Kruskal here because it builds adjacency lists and uses a lazy heap.

# 10. Limitations
- Synthetic roads and traffic; the map backdrop does not correspond to them.
- No live GPS, travel simulation, pre-emption, turn restrictions, hospital stage or return to base.
- One server, one lock, no authentication; not suitable for a network or real emergencies.
- The whole state file is rewritten after each change.
- Heap update by ID and ambulance lookup are linear.
- Browser features have no automated frontend unit tests.

# 11. Ethics of automated priority
- **A score is not triage.** Severity depends on what a caller says and what an operator types. An error there changes who is helped first. The operator must be able to override; here they can edit severity or assign an ambulance by hand.
- **Fairness.** Aging prevents neglect but can delay a new critical patient. Weights (100 and 5) are value judgements that the service, not the programmer, should set and review.
- **Unequal coverage.** Choosing the nearest unit can leave outer areas with slower service. Response times should be audited by zone.
- **Accountability and automation bias.** Operators may trust a ranked list too much. A real system should show reasons for each ranking (severity and wait are shown here) and keep a tamper-proof log; this prototype keeps only the last 200 events.
- **Failure and privacy.** Manual procedures are needed when software or power fails. Call descriptions can contain health data and need access control and retention rules.

# 12. References
1. Adelson-Velsky, G. M. and Landis, E. M. (1962). An algorithm for the organization of information. *Soviet Mathematics Doklady*, 3.
2. Cormen, T. H., Leiserson, C. E., Rivest, R. L. and Stein, C. (2022). *Introduction to Algorithms*, 4th ed. MIT Press.
3. Dijkstra, E. W. (1959). A note on two problems in connexion with graphs. *Numerische Mathematik*, 1.
4. Hart, P. E., Nilsson, N. J. and Raphael, B. (1968). A formal basis for the heuristic determination of minimum cost paths. *IEEE Transactions on Systems Science and Cybernetics*, 4(2).
5. Kruskal, J. B. (1956). On the shortest spanning subtree of a graph. *Proceedings of the AMS*, 7(1).
6. Prim, R. C. (1957). Shortest connection networks and some generalizations. *Bell System Technical Journal*, 36(6).
7. Tarjan, R. E. (1972). Depth-first search and linear graph algorithms. *SIAM Journal on Computing*, 1(2).
8. Williams, J. W. J. (1964). Algorithm 232: Heapsort. *Communications of the ACM*, 7(6).
9. Software: cpp-httplib 0.18.3, nlohmann/json 3.11.3, React, Vite, Leaflet, Recharts, Lucide, IBM Plex Sans. Map data © OpenStreetMap contributors.

# 13. Declaration of AI use
An AI assistant (Claude, by Anthropic) was used to extend an existing project: C++ backend changes, REST API, React frontend, tests, scripts and the draft of this report. The group must review everything, edit this statement to reflect what each member did, and add any other sources or tools used (including those behind the earlier C++ code).
