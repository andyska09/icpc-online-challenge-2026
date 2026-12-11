#!/usr/bin/env bash
set -euo pipefail
for f in scratch/instances/plain/*.in; do
    echo "$(basename "$f") $(scratch/bin/bound "$f" | awk '/^nb_bound|^log_points_bound/ { printf "%s ", $2 }')"
done
