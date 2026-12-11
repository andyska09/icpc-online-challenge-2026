import math
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

REAL = re.compile(r"\d{1,3}(\.\d{1,3})?")


def illegal(text):
    tokens = iter(text.split())

    def integer(low, high):
        token = next(tokens)
        if not re.fullmatch(r"\d+", token) or not low <= int(token) <= high:
            raise ValueError(f"bad integer {token}")
        return int(token)

    def real(high):
        token = next(tokens)
        if not REAL.fullmatch(token) or float(token) > high:
            raise ValueError(f"bad real {token}")
        return float(token)

    try:
        n = integer(1, 500)
        integer(1, 200000)
        integer(1, 10**15)
        for _ in range(n):
            real(100), integer(0, 50000), integer(1, 10000), integer(1, 10000)
        for high in (100, 1):
            for i in range(n):
                for j in range(n):
                    if real(high) != 0 and i == j:
                        raise ValueError("nonzero diagonal")
        m = integer(0, 5000)
        edges = [(integer(1, n), integer(1, n)) for _ in range(m)]
        if len(set(edges)) != m or any(u == v for u, v in edges):
            raise ValueError("repeated edge or loop")
        indegree = [0] * (n + 1)
        for _, v in edges:
            indegree[v] += 1
        ready = [a for a in range(1, n + 1) if indegree[a] == 0]
        for a in ready:
            for u, v in edges:
                if u == a:
                    indegree[v] -= 1
                    if indegree[v] == 0:
                        ready.append(v)
        if len(ready) != n:
            raise ValueError("cycle in the precedence graph")
        for _ in range(n):
            integer(integer(1, n), n)
        if next(tokens, None) is not None:
            raise ValueError("extra token")
    except (ValueError, StopIteration) as error:
        return str(error) or "too few tokens"
    return None


def parse(path):
    fields = defaultdict(list)
    for line in path.read_text().splitlines():
        key, value = line.split(":", 1)
        fields[key].append(value.split())
    return fields


def first(fields, key):
    return fields[key][0][0]


def score(scorer, instance, order, path):
    path.write_text(" ".join(order) + "\n")
    result = subprocess.run([scorer, instance, path], capture_output=True, text=True, check=False)
    fields = dict(line.split(": ", 1) for line in result.stdout.splitlines())
    cost = int(fields["cost"].split(" / ")[0]) if "cost" in fields else None
    return fields["valid"] == "yes", cost, float(fields["points"])


def main():
    root, scorer = Path(sys.argv[1]), sys.argv[2]
    (root / "orders").mkdir(exist_ok=True)
    failures = defaultdict(list)
    worst = defaultdict(float)
    counts = defaultdict(int)
    parts = defaultdict(lambda: defaultdict(list))
    for instance in sorted((root / "instances").glob("*.in")):
        name = instance.stem
        family = "degenerate" if name.count("_") >= 2 else name.split("_")[1]
        text = instance.read_text()
        n, budget = int(text.split()[0]), int(text.split()[2])
        brute = parse(root / "out" / f"{name}.brute")
        bound = parse(root / "out" / f"{name}.bound")
        counts["instances"] += 1

        if reason := illegal(text):
            failures["legal"].append(f"{name}: {reason}")
        if first(brute, "valid_orders") == "0":
            failures["valid order"].append(name)
            continue
        valid_orders = int(first(brute, "valid_orders"))
        if family == "tight" and valid_orders < int(first(brute, "orders_without_budget")):
            counts["tight with a binding budget"] += 1

        best, points_bound = float(first(brute, "best_points")), float(first(bound, "points_bound"))
        violation = best / points_bound - 1 if points_bound > 0 else best
        worst["a"] = max(worst["a"], violation)
        if violation > 1e-9:
            failures["a"].append(f"{name}: best {best} > bound {points_bound}")

        smith = int(first(bound, "cost_smith"))
        if int(first(brute, "cost_min_all")) != smith:
            failures["smith = least cost of all orders"].append(name)
        if "free" in name:
            counts["b"] += 1
            if int(first(brute, "cost_min")) != smith or valid_orders != math.factorial(n):
                failures["b"].append(name)
        worst["gap"] = max(worst["gap"], float(first(bound, "gap")))

        orders = [(True, int(first(brute, "best_cost")), best, brute["best_order"][0])]
        orders += [(f[0] == "1", int(f[1]), float(f[2]), f[3:]) for f in brute["sample"]]
        for k, (valid, cost, points, order) in enumerate(orders):
            counts["c"] += 1
            got = score(scorer, instance, order, root / "orders" / f"{name}_{k}.out")
            worst["c"] = max(worst["c"], abs(got[2] - points))
            if got[0] != valid or (valid and (got[1] != cost or abs(got[2] - points) > 1e-9)):
                failures["c"].append(f"{name} order {k}: ours {valid, cost, points}, scorer {got}")

        if best == 0:
            counts["best 0 points"] += 1
            continue
        best_cost, cost_min = int(first(brute, "best_cost")), int(first(brute, "cost_min"))
        nb_best = math.log(best / 100) + best_cost / budget
        nb_bound, nb_all = float(first(bound, "nb_bound")), float(first(brute, "nb_all"))
        nb_valid = float(first(brute, "nb_valid"))
        split = {"cost: constraints": (cost_min - smith) / budget,
                 "cost: coupling": (best_cost - cost_min) / budget,
                 "neighbour: assignment": nb_bound - nb_all,
                 "neighbour: constraints": nb_all - nb_valid,
                 "neighbour: coupling": nb_valid - nb_best}
        total = float(first(bound, "log_points_bound")) - math.log(best)
        worst["split"] = max(worst["split"], abs(total - sum(split.values())))
        for key, value in [("bound/best", total), *split.items()]:
            for group in (family, "all"):
                parts[group][key].append(value)

    print(f"instances: {counts['instances']}")
    print(f"tight instances with a binding budget: {counts['tight with a binding budget']}")
    print(f"instances where the best order has 0 points: {counts['best 0 points']}")
    print(f"max violation of (a), best/bound - 1: {worst['a']:.3e}")
    print(f"instances in (b): {counts['b']}, orders in (c): {counts['c']}")
    print(f"max |points - scorer points| in (c): {worst['c']:.3e}")
    print(f"max gap of the G0 search: {worst['gap']:.3e}, max split error: {worst['split']:.3e}")
    for check, items in sorted(failures.items()):
        print(f"FAIL {check}: {len(items)}")
        for item in items[:5]:
            print(f"  {item}")
    print("PASS" if not failures else "FAIL")

    print("\n| family: mean / worst | instances | " + " | ".join(parts["all"]) + " |")
    print("|:--|--:|" + "--:|" * len(parts["all"]))
    for group in ("free", "tight", "degenerate", "all"):
        cells = []
        for values in parts[group].values():
            factors = [math.exp(v) for v in values]
            cells.append(f"{sum(factors) / len(factors):.3f} / {max(factors):.3f}")
        print(f"| {group} | {len(parts[group]['bound/best'])} | " + " | ".join(cells) + " |")


if __name__ == "__main__":
    main()
