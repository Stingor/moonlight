"""Les essais des réglages à chaud de Sting-Bot, sans service ni réseau.

    python3 tools/moonbot_settings_test.py

Ils portent sur ce qui peut abîmer moonbot.env : une réécriture qui perd un
secret ou un commentaire, une affectation doublée dont la seconde l'emporte,
une valeur fautive acceptée.
"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import moonbot_settings as ms  # noqa: E402

ENV = """DB_PASSWORD=secret
# --- Sampling ---
#LLM_TEMPERATURE=0.85
LLM_TOP_K=40
LLM_MODEL=
"""


class EnvTextTest(unittest.TestCase):
    def test_reecrit_sur_place_sans_toucher_au_reste(self):
        out = ms.update_env_text(ENV, {"LLM_TOP_K": "20"})
        self.assertEqual(out, ENV.replace("LLM_TOP_K=40", "LLM_TOP_K=20"))

    def test_pose_sous_la_version_commentee(self):
        out = ms.update_env_text(ENV, {"LLM_TEMPERATURE": "0.7"})
        lines = out.splitlines()
        self.assertEqual(lines[lines.index("#LLM_TEMPERATURE=0.85") + 1], "LLM_TEMPERATURE=0.7")
        self.assertIn("DB_PASSWORD=secret", lines)

    def test_cle_nouvelle_en_fin_de_fichier(self):
        out = ms.update_env_text(ENV, {"ECHO_RATIO": "0.5"})
        self.assertEqual(out.splitlines()[-1], "ECHO_RATIO=0.5")

    def test_retrait_commente_l_affectation(self):
        out = ms.update_env_text(ENV, {"LLM_TOP_K": None})
        self.assertIn("#LLM_TOP_K=40", out.splitlines())
        self.assertNotIn("LLM_TOP_K", ms.parse_env_text(out))

    def test_doublon_neutralise(self):
        text = "LLM_TOP_K=40\nLLM_TOP_K=50\n"
        out = ms.update_env_text(text, {"LLM_TOP_K": "10"})
        self.assertEqual(ms.parse_env_text(out)["LLM_TOP_K"], "10")

    def test_lecture_garde_la_derniere(self):
        self.assertEqual(ms.parse_env_text("A=1\nA=2\n")["A"], "2")


class TunableTest(unittest.TestCase):
    def test_defaut_si_absent_ou_fautif(self):
        errors = []
        values = ms.tunable_values({"LLM_TOP_K": "beaucoup", "LLM_TEMPERATURE": "0.5"}, errors.append)
        self.assertEqual(values["LLM_TOP_K"], 40)
        self.assertEqual(values["LLM_TEMPERATURE"], 0.5)
        self.assertEqual(values["ECHO_RATIO"], 0.42)
        self.assertEqual(len(errors), 1)
        self.assertTrue(errors[0].startswith("LLM_TOP_K"))

    def test_bornes_et_choix(self):
        errors = ms.validate_changes({"LLM_TEMPERATURE": "3", "LLM_REASONING": "max",
                                      "INCONNU": "1", "LLM_TOP_P": "0.5", "LLM_MODEL": None})
        self.assertEqual(sorted(e.split(" :")[0] for e in errors),
                         ["INCONNU", "LLM_REASONING", "LLM_TEMPERATURE"])

    def test_interrupteur(self):
        self.assertIs(ms.tunable_values({})["BLANK_MODE"], False)
        self.assertIs(ms.tunable_values({"BLANK_MODE": "1"})["BLANK_MODE"], True)
        self.assertIs(ms.tunable_values({"BLANK_MODE": "0"})["BLANK_MODE"], False)
        self.assertTrue(ms.validate_changes({"BLANK_MODE": "oui"}))
        self.assertNotIn("BLANK_MODE", [t.key for t in ms.FORM_TUNABLES])

    def test_basculer_ne_gonfle_pas_le_fichier(self):
        once = ms.update_env_text(ENV, {"BLANK_MODE": "1"})
        twice = ms.update_env_text(ms.update_env_text(once, {"BLANK_MODE": "0"}), {"BLANK_MODE": "1"})
        self.assertEqual(twice, once)

    def test_une_seule_ligne(self):
        self.assertTrue(ms.validate_changes({"LLM_URL": "http://a\nDB_PASSWORD=x"}))

    def test_chaque_reglage_a_un_groupe_et_un_defaut_lisible(self):
        for tunable in ms.TUNABLES:
            self.assertIn(tunable.group, ms.GROUPS)
            self.assertEqual(tunable.parse(tunable.format(tunable.default)), tunable.default)


class NpcTunableTest(unittest.TestCase):
    def setUp(self):
        path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "moon", "moonbot.npc")
        with open(path, encoding="cp1252") as f:
            self.script = f.read()

    def test_defauts_du_pnj_identiques(self):
        """OnInit pose les défauts tant que la table n'est pas lue."""
        init = self.script[self.script.index("OnInit:"):]
        for tunable in ms.NPC_TUNABLES:
            found = re.search(r"^\t" + re.escape(tunable.npc_var) + r"\s*=\s*(\d+);", init, re.M)
            self.assertIsNotNone(found, f"{tunable.npc_var} absent d'OnInit")
            self.assertEqual(int(found.group(1)), tunable.npc_value(tunable.default), tunable.key)

    def test_noms_et_unites(self):
        names = [t.npc_var for t in ms.NPC_TUNABLES]
        self.assertEqual(len(names), len(set(names)))
        for tunable in ms.NPC_TUNABLES:
            self.assertIn(tunable.group, ms.NPC_GROUPS)
            self.assertLessEqual(len(tunable.npc_var), 31)
            self.assertLess(tunable.npc_value(tunable.maximum), 2 ** 31)
            self.assertEqual(tunable.parse(tunable.format(tunable.default)), tunable.default)
        self.assertEqual(ms.TUNABLE_BY_KEY["EVT_TRIP_CHANCE"].npc_value(1.5), 15)

    def test_absence_a_l_envers(self):
        values = ms.tunable_values({"EVT_TRIP_MIN_MIN": "40"}, tunables=ms.NPC_TUNABLES)
        self.assertEqual(len(ms.conflicts(values)), 1)
        self.assertEqual(ms.conflicts(ms.tunable_values({}, tunables=ms.NPC_TUNABLES)), [])


class FiguresTest(unittest.TestCase):
    def test_pseudos_normalises(self):
        self.assertEqual(ms.parse_figures('{"!Stingor": " note ", "vide": " "}'), {"stingor": "note"})

    def test_refus(self):
        for text in ('["a"]', '{"a": 1}', '{"!!": "x"}', "pas du json"):
            with self.assertRaises(ValueError):
                ms.parse_figures(text)

    def test_canaris(self):
        self.assertEqual(ms.missing_canaries("SBK7F3A SBK5D1C"), ["SBK2E9B"])


if __name__ == "__main__":
    unittest.main()
