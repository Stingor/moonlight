"""Les essais des points d'event du mode survivors, sans base ni serveur.

    python3 tools/survivors_rewards_test.py

Ils portent sur la règle (`survivors_rewards.py`) et sur ce que la file
(`survivors_verify_queue.py`) en fait, branchée sur une fausse base qui rend
des lignes écrites d'avance et retient le SQL qu'on lui donne. Le SQL lui-même
se joue dans une base jetable, à part (le cahier, section 8.8).
"""

import datetime
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import survivors_rewards as rewards  # noqa: E402
import survivors_verify_queue as queue  # noqa: E402


def utc(year, month, day, hour=0, minute=0):
    moment = datetime.datetime(year, month, day, hour, minute, tzinfo=datetime.timezone.utc)
    return int(moment.timestamp())


def run(run_id, user_id, score, arena=1, class_id=1, account_id=None, steps=1000, ruleset=13):
    return rewards.ChallengeRun(run_id, user_id, account_id or user_id * 10, ruleset, arena,
                                class_id, score, steps)


class WeekTest(unittest.TestCase):
    def test_week_is_iso_in_utc(self):
        # Dimanche 23:30 UTC est encore dans la semaine, quel que soit le fuseau
        # de la machine.
        self.assertEqual(rewards.iso_week_key(utc(2026, 12, 6, 23, 30)), 202649)
        self.assertEqual(rewards.iso_week_key(utc(2026, 12, 7, 0, 0)), 202650)

    def test_week_uses_the_iso_year_at_year_end(self):
        # 2026 commence un jeudi : elle a 53 semaines, et le vendredi 1er janvier
        # 2027 en fait partie.
        self.assertEqual(rewards.iso_week_key(utc(2027, 1, 1, 12)), 202653)
        self.assertEqual(rewards.iso_week_key(utc(2027, 1, 4)), 202701)

    def test_week_end_is_the_next_monday(self):
        self.assertEqual(rewards.week_end_utc(202649), utc(2026, 12, 7))
        self.assertEqual(rewards.week_end_utc(202653), utc(2027, 1, 4))


class RankedPointsTest(unittest.TestCase):
    def test_one_point_per_slice_of_score(self):
        self.assertEqual(rewards.ranked_points(49_999, 0), 0)
        self.assertEqual(rewards.ranked_points(50_000, 0), 1)
        self.assertEqual(rewards.ranked_points(170_000, 0), 3)

    def test_at_most_ten_per_run(self):
        self.assertEqual(rewards.ranked_points(10_000_000, 0), 10)

    def test_weekly_cap(self):
        self.assertEqual(rewards.ranked_points(500_000, 45), 5)
        self.assertEqual(rewards.ranked_points(500_000, 50), 0)
        self.assertEqual(rewards.ranked_points(500_000, 60), 0)


class CloseDecisionTest(unittest.TestCase):
    WEEK = 202649  # finie le lundi 7 décembre 2026 à 00:00 UTC

    def test_nothing_closes_before_tuesday_one_o_clock(self):
        self.assertEqual(rewards.close_decision(self.WEEK, utc(2026, 12, 7, 1), 0), rewards.CLOSE_WAIT)
        self.assertEqual(rewards.close_decision(self.WEEK, utc(2026, 12, 8, 0, 59), 0),
                         rewards.CLOSE_WAIT)
        self.assertEqual(rewards.close_decision(self.WEEK, utc(2026, 12, 8, 1), 0), rewards.CLOSE_NOW)

    def test_waits_for_verdicts_then_yields_at_72_hours(self):
        self.assertEqual(rewards.close_decision(self.WEEK, utc(2026, 12, 9, 23, 59), 1),
                         rewards.CLOSE_WAIT)
        self.assertEqual(rewards.close_decision(self.WEEK, utc(2026, 12, 10), 1), rewards.CLOSE_FORCED)


class ChallengeAwardsTest(unittest.TestCase):
    WEEK = 202649

    def awards(self, runs):
        return {award.user_id: award for award in rewards.challenge_awards(self.WEEK, runs)}

    def test_places_pay_by_band(self):
        runs = [run(user, user, 1_000_000 - user) for user in range(1, 53)]
        got = self.awards(runs)
        self.assertEqual((got[1].kind, got[1].place, got[1].points), (rewards.KIND_CHALLENGE_PLACE, 1, 30))
        self.assertEqual((got[2].place, got[2].points), (2, 20))
        self.assertEqual((got[10].place, got[10].points), (10, 20))
        self.assertEqual((got[11].place, got[11].points), (11, 10))
        self.assertEqual((got[50].place, got[50].points), (50, 10))
        self.assertEqual((got[51].kind, got[51].place, got[51].points),
                         (rewards.KIND_CHALLENGE_PLAYED, 0, 3))

    def test_one_reward_per_user_its_best_place(self):
        # Le compte 7 est 2e de l'arène 1 et 1er de l'arène 2 : il touche 30, une fois.
        runs = [run(1, 1, 900, arena=1), run(2, 7, 800, arena=1), run(3, 7, 100, arena=2)]
        got = rewards.challenge_awards(self.WEEK, runs)
        mine = [award for award in got if award.user_id == 7]
        self.assertEqual(len(mine), 1)
        self.assertEqual((mine[0].place, mine[0].points, mine[0].run_id), (1, 30, 3))

    def test_ranks_by_moonlight_account_not_game_account(self):
        # Deux comptes de jeu du même compte Moonlight ne prennent pas deux places.
        runs = [run(1, 5, 900, account_id=51), run(2, 5, 800, account_id=52), run(3, 6, 700)]
        got = self.awards(runs)
        self.assertEqual((got[5].place, got[5].account_id, got[5].run_id), (1, 51, 1))
        self.assertEqual(got[6].place, 2)

    def test_ties_follow_the_board_order(self):
        runs = [run(9, 1, 500, steps=100), run(4, 2, 500, steps=100), run(5, 3, 500, steps=200)]
        got = self.awards(runs)
        self.assertEqual((got[3].place, got[2].place, got[1].place), (1, 2, 3))

    def test_participation_goes_to_the_best_run_account(self):
        runs = [run(user, user, 1_000_000 - user) for user in range(1, 51)]
        runs += [run(100, 99, 10, account_id=991, arena=2), run(101, 99, 20, account_id=992, arena=3)]
        got = self.awards(runs)
        # Le compte 99 est 1er des arènes 2 et 3 : il prend la place 1, pas la participation.
        self.assertEqual(got[99].place, 1)
        runs = [run(user, user, 1_000_000 - user) for user in range(1, 51)]
        runs += [run(100, 99, 10, account_id=991), run(101, 99, 20, account_id=992)]
        got = self.awards(runs)
        self.assertEqual((got[99].kind, got[99].account_id, got[99].run_id),
                         (rewards.KIND_CHALLENGE_PLAYED, 992, 101))


class FakeDatabase:
    """Rend, pour chaque requête, la réponse de la première règle dont le motif y figure."""

    def __init__(self, answers, failing=()):
        self.answers = answers
        self.failing = failing
        self.played = []

    def run(self, sql):
        self.played.append(sql)
        for pattern in self.failing:
            if pattern in sql:
                raise queue.QueueError("base : refus")
        for pattern, rows in self.answers:
            if pattern in sql:
                return rows() if callable(rows) else rows
        return []


class DrainTest(unittest.TestCase):
    def setUp(self):
        self.verdicts = []
        self.judge = queue.judge
        queue.judge = lambda verifier, row: self.verdicts.pop(0)

    def tearDown(self):
        queue.judge = self.judge

    def test_proven_ranked_run_pays_in_its_verdict_transaction(self):
        self.verdicts = [("proven", "none", "")]
        pending = [["41", "13"] + ["0"] * 14]
        database = FakeDatabase([
            ("FROM `survivors_run` WHERE `verified` = 0", lambda: [pending.pop()] if pending else []),
            ("SELECT `board`, `user_id`", [["0", "7", str(utc(2026, 12, 6, 23, 30)), "260000"]]),
            ("COALESCE(SUM", [["47"]]),
        ])
        queue.drain(database, {13: "verifier"}, {}, now=lambda: 1)
        verdict = [sql for sql in database.played if sql.startswith("START TRANSACTION")][0]
        self.assertIn("`week` = 202649", [sql for sql in database.played if "COALESCE" in sql][0])
        self.assertIn("INSERT IGNORE INTO `survivors_reward`", verdict)
        self.assertIn(", 3, 1 FROM `survivors_run`", verdict)  # 5 par le score, 3 sous le plafond
        self.assertLess(verdict.index("survivors_reward"), verdict.index("COMMIT"))

    def test_challenge_run_pays_nothing_at_its_verdict(self):
        self.verdicts = [("proven", "none", "")]
        pending = [["42", "13"] + ["0"] * 14]
        database = FakeDatabase([
            ("FROM `survivors_run` WHERE `verified` = 0", lambda: [pending.pop()] if pending else []),
            ("SELECT `board`, `user_id`", [["1", "7", "0", "900000"]]),
        ])
        queue.drain(database, {13: "verifier"}, {}, now=lambda: 1)
        self.assertFalse(any("survivors_reward" in sql for sql in database.played))

    def test_a_verdict_that_never_writes_is_set_aside(self):
        failures = {}
        database = FakeDatabase(
            [("FROM `survivors_run` WHERE `verified` = 0", [["43", "13"] + ["0"] * 14])],
            failing=("START TRANSACTION",))
        for _ in range(queue.MOST_VERDICT_FAILURES):
            self.verdicts = [("refuted", "other_tally", "x")]
            with self.assertRaises(queue.QueueError):
                queue.drain(database, {13: "verifier"}, failures, now=lambda: 1)
        self.assertEqual(failures[43], queue.MOST_VERDICT_FAILURES)
        # La partie d'après passe : la requête exclut la partie mise de côté.
        database.answers = [("NOT IN (43)", [])]
        self.assertEqual(queue.drain(database, {13: "verifier"}, failures, now=lambda: 1), 0)
        self.assertIn("NOT IN (43)", database.played[-1])


class WaitingRunsTest(unittest.TestCase):
    def test_the_close_waits_for_lines_no_verifier_could_read(self):
        database = FakeDatabase([("SELECT `run_id`, `ruleset`", [["9", "17"]])])
        self.assertEqual(queue.waiting_runs(database, 202650), [(9, 17)])
        self.assertIn("(`verify_note` LIKE 'tool%' OR `verify_note` LIKE 'malformed_line%')",
                      database.played[-1])


class NightTest(unittest.TestCase):
    """La Nuit sans fin : son temps part au vérificateur, et ne paie rien."""

    def row(self, ruleset, board="0"):
        fields = ["44", str(ruleset), "5", "1", board] + [str(index) for index in range(5, 14)]
        return fields + ["0A0B", "18000"]

    def test_the_score_closes_the_line_from_its_ruleset_on(self):
        scored = queue.verifier_line(self.row(queue.FIRST_SCORED_RULESET, board="2"))
        self.assertEqual(scored.rstrip("\n").split("\t")[-2:], ["0A0B", "18000"])
        self.assertEqual(len(scored.split("\t")), queue.RUN_FIELDS)

    def test_an_older_verifier_reads_its_fifteen_fields(self):
        # Un binaire r11 à r16 compte ses champs : un seizième le ferait refuser
        # toutes les parties qui attendent.
        old = queue.verifier_line(self.row(queue.FIRST_SCORED_RULESET - 1))
        self.assertEqual(len(old.split("\t")), 15)
        self.assertEqual(old.rstrip("\n").split("\t")[-1], "0A0B")

    def test_a_proven_night_pays_nothing(self):
        judge = queue.judge
        self.addCleanup(setattr, queue, "judge", judge)
        queue.judge = lambda verifier, row: ("proven", "none", "")
        pending = [self.row(17, board="2")]
        database = FakeDatabase([
            ("FROM `survivors_run` WHERE `verified` = 0", lambda: [pending.pop()] if pending else []),
            ("SELECT `board`, `user_id`", [["2", "7", "0", "900000"]]),
        ])
        self.assertEqual(queue.drain(database, {17: "verifier"}, {}, now=lambda: 1), 1)
        self.assertFalse(any("survivors_reward" in sql for sql in database.played))


class CloseWeeksTest(unittest.TestCase):
    WEEK = 202649

    def database(self, waiting):
        return FakeDatabase([
            ("SELECT DISTINCT `week`", [[str(self.WEEK)]]),
            ("`verify_note` LIKE 'tool%'", waiting),
            (f"`verified` = {queue.PROVEN}", [["1", "7", "70", "13", "1", "1", "900000", "1000"]]),
        ])

    def test_a_run_arriving_monday_is_awaited(self):
        database = self.database([["5", "13"]])
        self.assertEqual(queue.close_weeks(database, {13: "v"}, now=lambda: utc(2026, 12, 8, 2)), 0)
        self.assertFalse(any("survivors_challenge_close` (" in sql for sql in database.played))

    def test_closes_once_nothing_waits(self):
        database = self.database([])
        self.assertEqual(queue.close_weeks(database, {13: "v"}, now=lambda: utc(2026, 12, 8, 2)), 1)
        closing = database.played[-1]
        self.assertTrue(closing.startswith("START TRANSACTION; INSERT INTO `survivors_challenge_close`"))
        self.assertIn("VALUES (7, 70, 2, 202649, 1, NULL, 202649, 1, 30,", closing)

    def test_yields_at_the_limit(self):
        database = self.database([["5", "12"]])
        self.assertEqual(queue.close_weeks(database, {13: "v"}, now=lambda: utc(2026, 12, 10)), 1)


if __name__ == "__main__":
    unittest.main()
