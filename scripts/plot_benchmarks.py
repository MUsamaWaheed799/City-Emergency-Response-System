"""Draw report graphs from a benchmark CSV (needs: pip install matplotlib)."""
import csv, sys
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
rows = list(csv.DictReader(open(sys.argv[1] if len(sys.argv) > 1 else "data/benchmark_results.csv")))
groups = {"routing": ["Dijkstra", "A*", "Dispatch decision"], "traversal": ["BFS", "DFS", "Tarjan SCC"],
          "spanning": ["Prim MST", "Kruskal MST", "Graph creation"], "structures": ["AVL insert (n records)", "AVL search (n records)", "Heap push + pop (n records)"]}
for name, ops in groups.items():
    plt.figure(figsize=(7, 4))
    for op in ops:
        r = [x for x in rows if x["operation"] == op]
        plt.plot([int(x["junctions"]) for x in r], [float(x["mean_ms"]) for x in r], marker="o", label=op)
    plt.xscale("log"); plt.yscale("log"); plt.xlabel("Junctions (n)"); plt.ylabel("Mean time (ms)"); plt.grid(alpha=.3); plt.legend(); plt.tight_layout()
    plt.savefig(f"docs/perf_{name}.png", dpi=130); plt.close()
