import csv
import sys

first, second, result = sys.argv[1:4]
with open(second) as f:
    other = {row["file"]: float(row["points"]) for row in csv.DictReader(f, delimiter="\t")}
with open(first) as f:
    reader = csv.DictReader(f, delimiter="\t")
    rows = list(reader)
    fields = reader.fieldnames
for row in rows:
    row["points"] = f"{(float(row['points']) + other[row['file']]) / 2:.10f}"
with open(result, "w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=fields, delimiter="\t")
    writer.writeheader()
    writer.writerows(rows)
