import subprocess
import sys
import time
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

LIMITS = ("0.5", "1", "2", "4")
CPSAT_SECONDS = 300


def thousandths(token):
    whole, _, frac = token.partition(".")
    return int(whole) * 1000 + int((frac + "000")[:3])


def parse(path):
    tokens = path.read_text().split()
    n = int(tokens[0])
    at = 3 + 4 * n
    gain = [[thousandths(tokens[at + i * n + j]) for j in range(n)] for i in range(n)]
    at += 2 * n * n
    m = int(tokens[at])
    edges = [(int(tokens[at + 1 + 2 * e]) - 1, int(tokens[at + 2 + 2 * e]) - 1) for e in range(m)]
    at += 1 + 2 * m
    intervals = [(int(tokens[at + 2 * i]), int(tokens[at + 2 * i + 1])) for i in range(n)]
    return n, gain, edges, intervals


def lkh(path):
    import elkai

    n, gain, _, _ = parse(path)
    matrix = [[0 if i == j else 100000 - gain[i][j] for j in range(n)] + [0] for i in range(n)] + [[0] * (n + 1)]
    start = time.perf_counter()
    tour = elkai.DistanceMatrix(matrix).solve_tsp(runs=3)[:-1]
    at = tour.index(n)
    return tour[at + 1 :] + tour[:at], "", time.perf_counter() - start


def cpsat(path):
    from ortools.sat.python import cp_model

    n, gain, edges, intervals = parse(path)
    model = cp_model.CpModel()
    tied = bool(edges) or any(interval != (1, n) for interval in intervals)
    pos = [model.NewIntVar(lo, hi, "") for lo, hi in intervals] if tied else []
    arcs, objective = [], []
    for i in range(n + 1):
        for j in range(n + 1):
            if i == j:
                continue
            arc = model.NewBoolVar("")
            arcs.append((i, j, arc))
            if i < n and j < n:
                objective.append(gain[i][j] * arc)
                if tied:
                    model.Add(pos[j] == pos[i] + 1).OnlyEnforceIf(arc)
            elif tied and i == n:
                model.Add(pos[j] == 1).OnlyEnforceIf(arc)
            elif tied:
                model.Add(pos[i] == n).OnlyEnforceIf(arc)
    model.AddCircuit(arcs)
    for u, v in edges:
        model.Add(pos[u] < pos[v])
    model.Maximize(sum(objective))
    solver = cp_model.CpSolver()
    solver.parameters.max_time_in_seconds = CPSAT_SECONDS
    solver.parameters.num_workers = 1
    start = time.perf_counter()
    status = solver.Solve(model)
    if status not in (cp_model.OPTIMAL, cp_model.FEASIBLE):
        return [], solver.StatusName(status), time.perf_counter() - start
    following = {i: j for i, j, arc in arcs if solver.Value(arc)}
    order, node = [], following[n]
    while node != n:
        order.append(node)
        node = following[node]
    return order, solver.StatusName(status), time.perf_counter() - start


def outside(task):
    method, path, out_dir = task
    order, status, seconds = (lkh if method == "lkh" else cpsat)(path)
    (out_dir / f"{path.stem}.{method}").write_text(" ".join(str(a + 1) for a in order) + "\n")
    return path.stem, method, status, seconds


def ours(solver, path, out_dir, limit):
    with open(path) as stdin, open(out_dir / f"{path.stem}.t{limit}", "w") as stdout:
        subprocess.run([solver, limit], stdin=stdin, stdout=stdout, check=True)


def score(scorer, path, order_path):
    report = subprocess.run([scorer, path, order_path], capture_output=True, text=True).stdout
    fields = dict(line.split(": ", 1) for line in report.splitlines() if ": " in line)
    if fields.get("valid") != "yes":
        return None
    return float(fields["gain"]), float(fields["points"])


def main():
    solver, scorer, set_dir = sys.argv[1], sys.argv[2], Path(sys.argv[3])
    out_dir = set_dir / "out"
    out_dir.mkdir(exist_ok=True)
    paths = sorted(set_dir.glob("*.in"))
    n_of = {p.stem: int(p.read_text().split()[0]) for p in paths}
    runs = [(p, "4.3") for p in paths] + [(p, t) for p in paths if p.stem.startswith("free_n500") for t in LIMITS]
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(lambda run: ours(solver, run[0], out_dir, run[1]), runs))
    tasks = [("lkh", p, out_dir) for p in paths if p.stem.startswith("free")]
    tasks += [("cpsat", p, out_dir) for p in paths if n_of[p.stem] <= 200]
    with ProcessPoolExecutor(2) as pool:
        statuses = {(stem, method): (status, seconds) for stem, method, status, seconds in pool.map(outside, tasks)}

    rows, failed = defaultdict(list), False
    for p in paths:
        mine = score(scorer, p, out_dir / f"{p.stem}.t4.3")
        others = {m: score(scorer, p, out_dir / f"{p.stem}.{m}") for m in ("lkh", "cpsat") if (p.stem, m) in statuses}
        if mine is None or None in others.values():
            print(f"invalid order on {p.stem}: ours {mine}, outside {others}")
            failed = True
            continue
        best_method = max(others, key=lambda m: others[m][0])
        best = others[best_method]
        matched = mine[0] >= best[0] - 5e-4
        status = statuses.get((p.stem, "cpsat"), ("", 0))[0]
        if not matched:
            failed = True
            print(f"miss\t{p.stem}\tours {mine[0]:.3f}\t{best_method} {best[0]:.3f}\tpoints {best[1] - mine[1]:+.6f}\t{status}")
        kind = p.stem.split("_")[0]
        rows[(kind, n_of[p.stem])].append((mine, others, matched, status))
    print("kind\tN\tours gain\tLKH gain\tCP-SAT gain (status)\toutside - ours points\tmatched")
    for (kind, n), group in sorted(rows.items()):
        mean = lambda values: sum(values) / len(values)
        lkh_gain = mean([o["lkh"][0] for _, o, _, _ in group]) if "lkh" in group[0][1] else float("nan")
        cp_gain = mean([o["cpsat"][0] for _, o, _, _ in group]) if "cpsat" in group[0][1] else float("nan")
        optimal = sum(s == "OPTIMAL" for _, _, _, s in group)
        gap = mean([max(o[m][1] for m in o) - mine[1] for mine, o, _, _ in group])
        print(f"{kind}\t{n}\t{mean([m[0] for m, _, _, _ in group]):.3f}\t{lkh_gain:.3f}\t{cp_gain:.3f} ({optimal} optimal)"
              f"\t{gap:+.6f}\t{sum(g[2] for g in group)}/{len(group)}")
    print("N=500 free, gain by time limit:")
    for t in LIMITS + ("4.3",):
        gains = [score(scorer, p, out_dir / f"{p.stem}.t{t}")[0] for p in paths if p.stem.startswith("free_n500")]
        if gains:
            print(f"  {t} s\t{sum(gains) / len(gains):.3f}\t" + " ".join(f"{g:.3f}" for g in gains))
    print("outside seconds:", {m: round(max(s for (_, mm), (_, s) in statuses.items() if mm == m), 1) for m in ("lkh", "cpsat")})
    print("FAIL" if failed else "PASS")


if __name__ == "__main__":
    main()
