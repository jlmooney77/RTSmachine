import unittest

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
                       dict(packages=game.ASSETS[:-1]), dict(packages=game.ASSETS + ["/Game/Games/Courier"]),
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

    def test_suite(self):
        stages = list(runner.options(["fey"])[1])
        self.assertLess(stages.index("quick-automation"), stages.index("fey-editor"))
        self.assertEqual("fey-packages" in stages, runner.desktop.HOST == "Windows")


if __name__ == "__main__":
    unittest.main()
