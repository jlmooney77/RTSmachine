"""Check lifecycle evidence in full Unreal logs, including travel and teardown."""
from pathlib import Path
import re
import sys


def verify(server, travel):
    for role, text in (("server", server), ("travel", travel)):
        events = re.findall(r"RTS authority lifecycle=(\w+)", text)
        if events != ["ready", "stopped"]:
            raise ValueError(f"{role}: unexpected authority transitions {events}")
    if "Dedicated authority ready" not in server:
        raise ValueError("Dedicated launch missing")
    if any(marker in server for marker in ("RTS presentation lifecycle=", "RTS presentation game=",
                                            "RTS theme id=", "RTS package assets loaded:")):
        raise ValueError("Dedicated authority initialized presentation")
    if "RTS presentation game=PolarField" not in travel or "RTS library return RTSMenu=ReferenceField" not in travel:
        raise ValueError("Missing local game or return")
    local = re.findall(r"RTS presentation lifecycle=(\w+)", travel)
    if len(local) < 4 or local != ["started", "stopped"] * (len(local) // 2):
        raise ValueError(f"Unbalanced local presentation lifetimes {local}")


if __name__ == "__main__":
    root = Path(sys.argv[1])
    verify(*[(root / role / "engine.log").read_text(encoding="utf8", errors="replace")
             for role in ("server", "travel")])
    print("Dedicated authority and local travel lifecycles verified")
