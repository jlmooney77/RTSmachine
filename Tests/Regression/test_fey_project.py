import unittest
import runpy
import tempfile
from pathlib import Path

import fey_project as game
import runner


class ProjectTests(unittest.TestCase):
    def test_package_definition_and_closure(self):
        spec = game.phase9.read(game.independent.ROOT / "Packages/ThoseInfernalFey.json")
        self.assertEqual(game.independent.definition(spec), game.SPEC)
        registry = "a" * 32
        report = dict(spec, registry=registry, packages=game.ASSETS)
        game.receipt(report, registry)
        for change in (dict(profile="Courier"), dict(manifest="CourierKit"), dict(registry="b" * 32),
                       dict(packages=game.ASSETS[:-1]), dict(packages=game.ASSETS + ["/Game/Models/Brownie"]), dict(packages=game.ASSETS + ["/Game/Games/Courier"]),
                       dict(scripts=["TIFPatrol", "CartRoute"])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                game.receipt(dict(report, **change), registry)

    def test_patrol_requires_identity_position_and_one_state(self):
        log = """RTS manifest id=TIFCore game=ThoseInfernalFey entry=ProvingGround
RTS systems combat=0 abilities=0 ai=0
RTS registry root=TIFCore id=12345678901234567890123456789012
Running script TIFPatrol
K1001 XYZ (520.000, 0.000, 0.000)
Script complete
RTS state tick=23 hash=0123456789ABCDEF"""
        self.assertEqual(game.patrol(log)["hash"], "0123456789ABCDEF")
        for bad in (log + "\n" + log, log + "\nLog: Error: failed", log.replace("K1001", "K801"),
                    log.replace("520.", "0."), log.replace("23 hash", "22 hash"), log.replace("ai=0", "ai=1"),
                    log.replace("TIFCore", "Other"), log.replace("Script complete", "")):
            with self.assertRaises(ValueError):
                game.patrol(bad)

    def test_trustee_source(self):
        art = game.independent.ROOT / "Games/ThoseInfernalFey/Art/trustee.py"
        source = runpy.run_path(str(art))
        faces = source["model"]()
        self.assertEqual(faces, source["model"]())
        self.assertTrue(500 <= len(faces) <= 12000)
        self.assertTrue(32 <= sum(row[0] == "TEAM00" for row in faces) < len(faces)/3)
        points = [vertex for row in faces for vertex in row[1:]]
        self.assertEqual(min(p[2] for p in points), 0)
        self.assertTrue(155 <= max(p[2] for p in points) <= 195)
        self.assertTrue(all(abs(v) <= 250 for point in points for v in point))
        with tempfile.TemporaryDirectory() as folder:
            file = Path(folder) / "Trustee.tri"
            source["export"](file)
            self.assertEqual(len(file.read_bytes().splitlines()), len(faces))

    @unittest.skipUnless(game.os.name == "nt", "Win64 rendered acceptance")
    def test_silhouette_rejects_blank_and_swapped_teams(self):
        from PIL import Image
        sample = game.independent.ROOT / "Games/ThoseInfernalFey/Documentation/TrusteeTeams.png"
        game.silhouette(sample)
        with tempfile.TemporaryDirectory() as folder, Image.open(sample) as png:
            bad = Path(folder) / "bad.png"
            for image in (Image.new("RGB", png.size), png.transpose(Image.Transpose.FLIP_LEFT_RIGHT),
                          png.resize((640, 360))):
                image.save(bad)
                with self.assertRaises(ValueError):
                    game.silhouette(bad)

    def test_suite(self):
        stages = list(runner.options(["fey"])[1])
        self.assertLess(stages.index("quick-automation"), stages.index("fey-editor"))
        self.assertEqual("fey-packages" in stages, runner.desktop.HOST == "Windows")


if __name__ == "__main__":
    unittest.main()
