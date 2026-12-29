"""Validate rendered host measurements against the remote snapshot log."""
import argparse
import json
from statistics import median
import math
from pathlib import Path
import re
import sys


def summarize(host, client):
    for problem in ("Snapshot mismatch", "Fatal error:", "Assertion failed:", "Ensure condition failed", "BroadcastNetworkFailure", ": Error:"):
        if problem in host or problem in client:
            raise ValueError(f"Invalid performance log: {problem}")
    if "taken with size: 1600 x 900" not in host:
        raise ValueError("Missing 1600 x 900 host capture")
    received = {int(n) for n in re.findall(r"Received Snapshot tick=\d+ entities=(\d+)", client)}
    rows = []
    for line in host.splitlines():
        if "RTS_PERF count=" not in line:
            continue
        tokens = line.split("RTS_PERF ", 1)[1].split()
        fields = dict(token.split("=") for token in tokens)
        if len(fields) != len(tokens):
            raise ValueError("Duplicate measurement")
        row = {key: float(fields[key]) if key in ("seconds", "tick_us", "p95_ms")
               else int(fields[key]) for key in
               "count seconds ticks tick_us frames p95_ms resident_bytes out_bytes ramp_bytes".split()}
        if "advances" in fields or "advance_p95_us" in fields:
            advances = int(fields.get("advances", 0))
            p95 = float(fields.get("advance_p95_us", 0))
            if not 0 < advances <= min(row["ticks"], row["frames"]) or row["ticks"] > advances*8 or not p95 > 0:
                raise ValueError("Inconsistent simulation advance sample")
            row.update(advances=advances, advance_p95_us=p95)
        if any(not math.isfinite(v) or v < 0 for v in row.values()):
            raise ValueError(f"Invalid measurement: {row}")
        if (row["seconds"] < 5 or row["ticks"] < 1 or row["frames"] < 2 or
                min(row["tick_us"], row["p95_ms"], row["resident_bytes"]) <= 0):
            raise ValueError(f"Insufficient sample: {row}")
        if row["count"] not in received:
            raise ValueError(f"Missing client population {row['count']}")
        if row["count"] > 2 and not row["ramp_bytes"]:
            raise ValueError("No outbound population update measured")
        row.update(fps=round(row["frames"] / row["seconds"], 2),
                   resident_mib=round(row["resident_bytes"] / 1048576, 2),
                   out_bytes_per_second=round(row["out_bytes"] / row["seconds"], 2))
        rows.append(row)
    if [row["count"] for row in rows] != [2, 64, 256]:
        raise ValueError("Expected exactly one sample each for 2, 64 and 256 vehicles")
    environment = dict(re.findall(
        r'Metadata set : (platform|config|engineversion|cpu|gpu|gpudriver|rhiname)="([^"]+)"', host))
    return {"viewport": [1600, 900], "samples": rows, "environment": environment}


COUNTS = (2, 64, 256)
METRICS = ("tick_us", "fps", "p95_ms", "resident_mib", "out_bytes_per_second", "ramp_bytes",
           "free_median_us", "free_p95_us", "traffic_median_us", "traffic_p95_us")


def movement(text):
    samples = {count: {} for count in COUNTS}
    for line in text.splitlines():
        count, flag, middle, high = line.split()
        count = int(count)
        if count not in samples or flag not in ("0", "1"):
            raise ValueError("Unexpected movement case")
        prefix = "traffic" if flag == "1" else "free"
        middle, high = float(middle), float(high)
        if not 0 < middle <= high < math.inf or prefix + "_median_us" in samples[count]:
            raise ValueError("Invalid or repeated movement sample")
        samples[count].update({prefix + "_median_us": middle, prefix + "_p95_us": high})
    if any(len(row) != 4 for row in samples.values()):
        raise ValueError("Incomplete movement profile")
    return samples


def read_run(folder, legacy=False):
    def read(name):
        return (folder / name).read_text(encoding="utf-8", errors="replace")

    result = summarize(read("host.txt"), read("client.txt"))
    costs = movement(read("movement.txt"))
    for row in result["samples"]:
        if not legacy and "advances" not in row:
            raise ValueError("Missing advance measurements. Rebuild the editor.")
        row.update(costs[row["count"]])
    return result


def compare(before, after):
    folders = before + after
    if min(len(before), len(after)) < 3 or len({p.resolve() for p in folders}) != len(folders):
        raise ValueError("Supply at least three distinct run directories per build")
    def named_run(folder, legacy):
        name = folder.parent.name if folder.name == "performance" else folder.name
        return dict(read_run(folder, legacy), run=name)

    groups = [[named_run(folder, legacy) for folder in paths]
              for paths, legacy in ((before, True), (after, False))]
    expected = groups[0][0]["environment"]
    if not expected or any(run["environment"] != expected for group in groups for run in group):
        raise ValueError("Missing or mismatched host metadata")
    rows = []
    for index, count in enumerate(COUNTS):
        row = {"count": count}
        for key in (*METRICS, "advance_p95_us"):
            if not all(key in run["samples"][index] for group in groups for run in group):
                continue
            old, new = (median(run["samples"][index][key] for run in group) for group in groups)
            row[key] = dict(before=old, after=new, change_pct=round(100*(new-old)/old, 2) if old else None)
        rows.append(row)
    return dict(medians=rows, before=groups[0], after=groups[1])


if __name__ == "__main__":
    if sys.argv[1:2] == ["compare"]:
        parser = argparse.ArgumentParser(description="Compare repeated RTS performance runs")
        for group in ("before", "after"):
            parser.add_argument("--" + group, type=Path, nargs="+", required=True)
        args = parser.parse_args(sys.argv[2:])
        result = compare(args.before, args.after)
    else:
        folder = Path(sys.argv[1])
        result = read_run(folder)
        (folder / "baseline.json").write_text(json.dumps(result, indent=2, allow_nan=False) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2, allow_nan=False))
