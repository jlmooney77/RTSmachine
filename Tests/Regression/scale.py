"""Validate two independent scale passes. Timing is descriptive, correctness is mandatory."""
import json
import math
import os
from pathlib import Path
import re
import sys

# Each tuple holds tick count, movement events, arrivals and blocked routes.
EXPECTED = {("idle", n): (240, 0, 0, 0) for n in (256, 1024, 4096)}
EXPECTED.update({("march", n): (240+(n-1)//1024, n*240, n, 0) for n in (256, 1024, 4096)})
EXPECTED.update({
    ("row", 1024): (240, 245760, 1024, 0),
    ("jam", 1024): (120, 13312, 512, 512),
    ("endurance", 1024): (72000, 73728000, 307200, 0),
})
BUDGET = 50000


def parse(text):
    rows = {}
    for line in text.splitlines():
        name, count, ticks, moved, arrived, blocked, over, mid, high, peak, digest = line.split()
        key = name, int(count)
        counts = tuple(map(int, (ticks, moved, arrived, blocked)))
        if key in rows or counts != EXPECTED.get(key):
            raise ValueError(f"Unexpected scale case or event totals: {line}")
        mid, high, peak = map(float, (mid, high, peak))
        over = int(over)
        if not (0 <= mid <= high <= peak < math.inf and peak > 0 and
                0 <= over <= counts[0] and bool(over) == (peak > BUDGET)):
            raise ValueError(f"Invalid scale timings: {line}")
        if not re.fullmatch("[0-9a-f]{16}", digest):
            raise ValueError(f"Invalid checkpoint digest: {line}")
        rows[key] = dict(scenario=name, units=key[1], ticks=counts[0], moved=counts[1],
                         arrived=counts[2], blocked=counts[3], over_budget=over,
                         median_us=mid, p95_us=high, max_us=peak, checkpoints=digest)
    if rows.keys() != EXPECTED.keys():
        raise ValueError("Incomplete scale run")
    return rows


def report(first, second):
    runs = [parse(first), parse(second)]
    for key in EXPECTED:
        if runs[0][key]["checkpoints"] != runs[1][key]["checkpoints"]:
            raise ValueError(f"Simulation diverged in {key}")
    passing = [n for name, n in EXPECTED if name == "march" and
               all(run[name, n]["p95_us"] <= BUDGET for run in runs)]
    return dict(tick_budget_us=BUDGET, largest_march_within_p95_budget=max(passing, default=0),
                runs=[list(run.values()) for run in runs])


if __name__ == "__main__":
    folder = Path(os.environ["RTS_CASE_DIR"])
    result = report(*(folder.joinpath(name).read_text(encoding="ascii") for name in ("first.txt", "second.txt")))
    (folder / "capacity.json").write_text(json.dumps(result, indent=2, allow_nan=False) + "\n", encoding="utf8")
    print("Verified two scale passes. Largest tested march within p95 budget:",
          result["largest_march_within_p95_budget"])
