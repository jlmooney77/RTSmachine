"""Validate rendered host measurements against the remote snapshot log."""
import json
import math
from pathlib import Path
import re
import sys


def summarize(host, client):
    if "taken with size: 1600 x 900" not in host:
        raise ValueError("Missing 1600 x 900 host capture")
    received = {int(n) for n in re.findall(r"Received Snapshot tick=\d+ entities=(\d+)", client)}
    rows = []
    for line in host.splitlines():
        if "RTS_PERF count=" not in line:
            continue
        fields = dict(token.split("=") for token in line.split("RTS_PERF ", 1)[1].split())
        row = {key: float(fields[key]) if key in ("seconds", "tick_us", "p95_ms")
               else int(fields[key]) for key in
               "count seconds ticks tick_us frames p95_ms resident_bytes out_bytes ramp_bytes".split()}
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
    return {"viewport": [1600, 900], "samples": rows}


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    result = summarize(*[(folder / name).read_text(encoding="utf-8", errors="replace")
                         for name in ("host.txt", "client.txt")])
    report = json.dumps(result, indent=2, allow_nan=False)
    (folder / "baseline.json").write_text(report + "\n", encoding="utf-8")
    print(report)
