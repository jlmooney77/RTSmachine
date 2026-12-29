"""Exercise the real Win64 commandlet without editing the working project's assets."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def verify():
    root = Path(__file__).resolve().parents[2]
    editor = Path(os.environ["UE_ROOT"]).resolve() / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    with tempfile.TemporaryDirectory(prefix="RTS validation ") as folder:
        copy = Path(folder)
        plugin = Path("Plugins/RTSCore")
        for name in (Path("RTSmachine.uproject"), plugin / "RTSCore.uplugin"):
            (copy / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / name, copy / name)
        for base in (Path(), plugin):
            binaries = base / "Binaries/Win64"
            (copy / binaries).mkdir(parents=True)
            for file in (root / binaries).glob("UnrealEditor*"):
                if file.suffix in (".dll", ".modules"):
                    shutil.copy2(file, copy / binaries)
        shutil.copytree(root / "Config", copy / "Config")
        shutil.copytree(root / "Content", copy / "Content", ignore=shutil.ignore_patterns(
            "Developers", "Collections", "Alchemists.uasset"))
        result = subprocess.run([editor, copy / "RTSmachine.uproject", "-run=RTSValidateContent",
                                 "-NullRHI", "-unattended", "-nopause", "-NoP4", "-NoSound", "-stdout"],
                                capture_output=True, timeout=180)
        report = copy / "Saved/ContentValidation.txt"
        if not report.exists():
            raise RuntimeError(result.stdout[-2000:].decode(errors="replace"))
        text = report.read_text(encoding="utf-8")
        if result.returncode == 0 or not any("BastionWatch" in line and "Missing Faction / Alchemists" in line
                                             for line in text.splitlines()):
            raise RuntimeError(f"Expected missing faction and failure, got {result.returncode}\n{text}")
        print("PASS: BastionWatch rejected without Alchemists")


if __name__ == "__main__":
    verify()
