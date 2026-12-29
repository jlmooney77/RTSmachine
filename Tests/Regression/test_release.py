"""Release engineering tests use small temporary repositories and mock packages."""
import json
import os
from pathlib import Path
import stat
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import release
import release_build


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="RTS release ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.payload = self.root / "archive/Windows"
        self.payload.mkdir(parents=True)
        self.output = self.root / "output"
        self.meta = dict(schema=1, version="v1.2.3", target="Windows", configuration="Development",
                         engine={"MajorVersion": 5, "MinorVersion": 9}, commit="1"*40, tag_object="2"*40,
                         validation=["RTS validation passed | 1 definitions | 0 errors | 0 warnings"])
        self.game = self.payload / "RTSmachine.exe"
        self.game.write_bytes(b"launcher")
        (self.payload / "Data").mkdir()
        (self.payload / "Data/Rules.txt").write_bytes(b"game rules")

    def publish(self):
        return release.publish(self.payload, self.meta, self.output)

    def test_repeat_and_preserve(self):
        directory = self.publish()
        path = release.verify(directory)
        original = path.read_bytes()
        os.utime(self.game, (1700000000, 1700000000))
        self.assertEqual(self.publish(), directory)
        other = release.publish(self.payload, self.meta, self.root / "second")
        self.assertEqual(original, release.verify(other).read_bytes())
        self.game.write_bytes(b"modified")
        with self.assertRaisesRegex(ValueError, "differs"):
            self.publish()
        self.assertEqual(original, path.read_bytes())
        with zipfile.ZipFile(path) as archive:
            self.assertEqual(archive.namelist(), ["Windows/Data/Rules.txt", "Windows/RTSmachine.exe", "manifest.json"])
            self.assertEqual(archive.read("manifest.json"), (directory / "manifest.json").read_bytes())

    def test_tampering_and_truncation(self):
        directory = self.publish()
        path = release.verify(directory)
        manifest = directory / "manifest.json"
        before = manifest.read_bytes()
        manifest.write_bytes(before + b" ")
        with self.assertRaisesRegex(ValueError, "disagree"):
            release.verify(directory)
        manifest.write_bytes(before)
        path.write_bytes(path.read_bytes()[:-10])
        with self.assertRaisesRegex(ValueError, "checksum"):
            release.verify(directory)

    def test_smoke_checks_digest_before_launch(self):
        folder = self.publish()
        def run(cmd, **kw):
            self.assertEqual(cmd[-1], "game-definitions")
            root = Path(kw["env"]["RTS_ARCHIVE"])
            self.assertEqual((root / "Windows/RTSmachine.exe").read_bytes(), b"launcher")
        with patch("release.desktop.HOST", "Windows"), patch.object(release, "ROOT", self.root), \
                patch("release.subprocess.run", side_effect=run) as launch:
            release.smoke(folder)
            (folder / "SHA256SUMS").write_bytes(b"invalid")
            with self.assertRaisesRegex(ValueError, "checksum"):
                release.smoke(folder)
            launch.assert_called_once()

    def test_version_paths_and_links(self):
        for bad in ("latest", "v1.2", "../v1.2.3", "v01.2.3", "--help"):
            with self.assertRaises(ValueError):
                release_build.source(bad)
        for bad in ("Windows/../evil", "Windows/C:evil", "/Windows/exe", "Windows//x", "Windows/a\\b"):
            with self.assertRaises(ValueError):
                release.check_name(bad, "Windows")
        release.check_link("Mac/Framework/Current", "../Other")
        for bad in ("/tmp/file", "../../escape", "C:\\file"):
            with self.assertRaises(ValueError):
                release.check_link("Mac/Framework/Current", bad)

    @unittest.skipIf(os.name == "nt", "POSIX bundle permissions")
    def test_mac_modes_and_links(self):
        payload = self.payload.rename(self.payload.with_name("Mac"))
        app = payload / "Binary"
        app.write_bytes(b"app")
        app.chmod(0o755)
        (payload / "Link").symlink_to("Binary")
        folder = release.publish(payload, dict(self.meta, target="Mac"), self.output)
        with zipfile.ZipFile(release.verify(folder)) as archive:
            self.assertTrue(archive.getinfo("Mac/Binary").external_attr >> 16 & 0o111)
            self.assertTrue(stat.S_ISLNK(archive.getinfo("Mac/Link").external_attr >> 16))
            self.assertEqual(archive.read("Mac/Link"), b"Binary")

    def test_bundle_requires_complete_archive(self):
        receipt = dict(self.meta, targets=["Windows"])
        del receipt["target"], receipt["schema"]
        (self.root / "build.json").write_text(json.dumps(receipt), encoding="utf8")
        with patch.object(release, "OUTPUT", self.output), patch.object(release, "source", return_value={"commit": "changed"}):
            with self.assertRaisesRegex(ValueError, "Tag"):
                release.bundle(self.root)
        with patch.object(release, "OUTPUT", self.output), patch.object(release, "source", return_value={"commit": receipt["commit"]}):
            with self.assertRaisesRegex(ValueError, "Missing"):
                release.bundle(self.root)
        self.assertFalse(self.output.exists())

    def test_invalid_receipt(self):
        for report in ([], ["RTS validation failed"], ["ERROR broken", *self.meta["validation"]]):
            with self.assertRaisesRegex(ValueError, "validation"):
                release.label(dict(self.meta, validation=report))
        with self.assertRaisesRegex(ValueError, "5.9"):
            release.label(dict(self.meta, engine={"MajorVersion": 5, "MinorVersion": 8}))

    def test_dedicated_targets(self):
        targets = ["WindowsServer", "WindowsClient"]
        receipt = dict(self.meta, targets=targets)
        del receipt["target"], receipt["schema"]
        (self.root / "build.json").write_text(json.dumps(receipt), encoding="utf8")
        for role in ("Server", "Client"):
            directory = self.root / "archive" / ("Windows" + role)
            exe = "RTSmachine" + role + ".exe"
            for path in (directory / exe, directory / "RTSmachine/Binaries/Win64" / exe,
                         directory / "RTSmachine/Content/Paks/game.pak"):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(role.encode())
        with patch.object(release, "OUTPUT", self.output), patch.object(release, "source", return_value={"commit": receipt["commit"]}):
            release.bundle(self.root)
        for target in targets:
            folder = self.output / release.label(dict(self.meta, target=target))
            with zipfile.ZipFile(release.verify(folder)) as archive:
                self.assertTrue(all(n.startswith(target + "/") or n == "manifest.json" for n in archive.namelist()))

    def test_clean_tag_build(self):
        def git(*args):
            subprocess.run(["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                            "-c", "commit.gpgSign=false", "-c", "tag.gpgSign=false", *args],
                           cwd=self.root, check=True, capture_output=True)
        git("init")
        script = self.root / "package.sh"
        script.write_text("echo tagged\n", encoding="utf8")
        git("add", "package.sh")
        git("commit", "-m", "test")
        git("tag", "v1.2.2")
        git("tag", "-a", "v1.2.3", "-m", "candidate")
        script.write_text("echo modified\n", encoding="utf8")
        engine = self.root / "UE"
        version = engine / "Engine/Build/Build.version"
        version.parent.mkdir(parents=True)
        version.write_text(json.dumps(self.meta["engine"]), encoding="utf8")
        run = subprocess.run

        def fake(command, **kwargs):
            if command[0] == "git":
                return run(command, **kwargs)
            exported = kwargs["cwd"]
            self.assertEqual((exported / "package.sh").read_text().strip(), "echo tagged")
            self.assertFalse((exported / "archive").exists())
            saved = exported / "Saved"
            saved.mkdir()
            (saved / "ContentValidation.txt").write_text(self.meta["validation"][0], encoding="utf8")

        with patch.object(release_build, "ROOT", self.root), patch.dict(os.environ, UE_ROOT=str(engine), RTS_BASH="bash"):
            with self.assertRaisesRegex(ValueError, "annotated"):
                release_build.source("v1.2.2")
            with patch("release_build.subprocess.run", side_effect=fake):
                job = release_build.build("v1.2.3")
            receipt = json.loads((job / "build.json").read_bytes())
            self.assertEqual(receipt["commit"], release_build.git("rev-parse", "HEAD"))
            self.assertNotEqual(receipt["tag_object"], receipt["commit"])
            self.assertEqual(script.read_text().strip(), "echo modified")
