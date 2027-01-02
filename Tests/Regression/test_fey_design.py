"""Positive and mutation tests for the Phase 10 design checkpoint."""
import unittest

import fey_design as design


class DesignTests(unittest.TestCase):
    def setUp(self):
        self.data = design.load()
        self.fey = design.index(self.data["factions"])["fey"]
        self.units = design.index(self.fey["units"])
        self.rules = self.fey["requirements"]

    def reject(self, message):
        with self.assertRaisesRegex(ValueError, message):
            design.validate(self.data)

    def test_both_openings(self):
        results = design.validate(self.data)
        for side, output in (("fey", "dust"), ("infernal", "flame")):
            tiers = results[side]
            first = set().union(*tiers["tier1"])
            self.assertTrue({output, "repair"} <= first)
            self.assertFalse({"wishwright", "ferry"} & first)
        self.assertIn("wishwright", set().union(*results["fey"]["tier2"]))

    def test_ritual_purchases(self):
        ritual = self.fey["ritual"]
        count = ritual["initial"]
        self.assertEqual(design.ritual_level(ritual, count, True), 0)
        for expected in range(1, 6):
            count = design.purchase(ritual, count, 1, True)
            self.assertEqual(design.ritual_level(ritual, count, True), expected)
            self.assertEqual(design.ritual_level(ritual, count, True, False), 0)
        self.assertEqual(design.purchase(ritual, 0, 5, True), 5)
        for start, amount, completed in [(0, 1, False), (0, 0, True), (0, -1, True),
                                         (4, 2, True), (5, 1, True), (0, 1.5, True)]:
            with self.assertRaises(ValueError):
                design.purchase(ritual, start, amount, completed)

    def test_cap_change(self):
        self.fey["ritual"]["maximum"] = 6
        self.reject("Ring contract")

    def test_effect_only(self):
        self.fey["ritual"]["representation"] = "unit"
        self.reject("Ring contract")

    def test_ritual_mandatory(self):
        self.rules["dust"].remove("ritual")
        self.reject("Ring purchase")

    def test_brazier_without_staff(self):
        design.index(self.data["factions"])["infernal"]["requirements"]["flame"].append("shade")
        self.reject("automatic Brazier")

    def test_both_workers_repair(self):
        for side in self.data["factions"]:
            side["workerDuties"].remove("repair")
            self.reject("worker capabilities")
            side["workerDuties"].append("repair")

    def test_opening_site_required(self):
        self.rules["tier2"].remove("court")
        self.reject("progression")

    def test_no_ring_recruitment(self):
        self.units["reaver"]["site"] = "ring"
        self.reject("harvesting sites")

    def test_missing_infernal_candidate(self):
        design.index(self.data["factions"])["infernal"]["units"].pop(1)
        self.reject("Infernal candidates")

    def test_duplicate(self):
        self.fey["units"].append(self.units["trustee"])
        self.reject("duplicate")

    def test_foreign_site(self):
        self.units["reaver"]["site"] = "palace"
        self.reject("producer")

    def test_locked_builder(self):
        self.rules["build"].append("wishwright")
        self.reject("blocked at tier 1")

    def test_locked_repair(self):
        self.rules["repair"].append("tier2")
        self.reject("blocked at tier 1")

    def test_refinement_cycle(self):
        self.rules["build"].append("dust")
        self.reject("blocked at tier 1")

    def test_foreign_currency(self):
        self.rules["tier2"].append("flame")
        self.reject("invalid requirements")

    def test_early_auxiliary(self):
        self.units["wishwright"]["tier"] = 1
        self.reject("Fey tiers")

    def test_retired_worker(self):
        self.units["trustee"]["title"] = "Brownie"
        self.reject("excluded recruit")

    def test_environmental_resource(self):
        design.index(self.data["resources"])["resin"]["owner"] = "fey"
        self.reject("resource contract")

    def test_ability_reference(self):
        design.index(self.data["abilities"])["eye"]["unit"] = "fachan"
        self.reject("ability eye")

    def test_late_technology_cycle(self):
        self.rules["tier3"].append("balorite")
        self.reject("blocked at tier 2")


if __name__ == "__main__":
    unittest.main(verbosity=2)
