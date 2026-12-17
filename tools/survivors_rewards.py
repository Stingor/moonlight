"""Les points d'event que rapportent les parties prouvées du mode survivors.

La file de vérification (`survivors_verify_queue.py`) est le seul écrivain des
lignes de `survivors_reward` : ce module en tient la règle, sans base ni
serveur, pour qu'elle s'éprouve seule (`survivors_rewards_test.py`). Le serveur
de carte ne fait que verser les lignes (`src/map/survivors_reward.cpp`).

Le cahier des récompenses de moonclient, section 8, en tient le dessin :

- une partie CLASSÉE prouvée (`board` 0) paie à son verdict un point par
  tranche de 50 000 de score, au plus 10, et au plus 50 par semaine pour un
  même compte Moonlight (`user_id`), tous ses comptes de jeu ensemble ;
- le DÉFI de la semaine (`board` 1) paie à sa clôture : chaque tableau
  (`ruleset`, `arena`, `class_id`) classe les comptes Moonlight, et chacun ne
  touche que son meilleur rang, 30 au premier, 20 du 2e au 10e, 10 du 11e au
  50e ; à défaut, 3 points pour avoir joué une partie prouvée ;
- la semaine d'une partie est celle de son jeton (`issued_at`), en UTC et en
  année ISO, notée année x 100 + semaine, comme la colonne `week` du serveur.
"""

import datetime
from dataclasses import dataclass

# Les genres de `survivors_reward.kind`.
KIND_RANKED = 1
KIND_CHALLENGE_PLACE = 2
KIND_CHALLENGE_PLAYED = 3

# Les valeurs de `survivors_run.board`.
BOARD_RANKED = 0
BOARD_CHALLENGE = 1

RANKED_SCORE_PER_POINT = 50_000
RANKED_MOST_POINTS_PER_RUN = 10
RANKED_MOST_POINTS_PER_WEEK = 50

# (dernière place payée, points), dans l'ordre des places.
CHALLENGE_PLACE_POINTS = ((1, 30), (10, 20), (50, 10))
CHALLENGE_PLAYED_POINTS = 3

# Un jeton vit 24 h au serveur de carte (`SURVIVORS_TICKET_LIFETIME_S`), et la
# déconnexion ne le jette pas : une partie de la semaine peut encore arriver
# jusqu'à 24 h après la fin de son dimanche. La clôture attend cela, plus une
# marge, puis les verdicts ; au plus tard, elle cède.
TICKET_LIFETIME_S = 86_400
CLOSE_MARGIN_S = 3_600
CLOSE_LATEST_S = 72 * 3_600

SECONDS_PER_DAY = 86_400
DAYS_PER_WEEK = 7
WEEKS_PER_YEAR_FACTOR = 100

# Les notes d'une partie illisible sans que le joueur y soit pour rien : l'outil a
# dépassé son délai ou planté, ou il n'a pas reconnu la ligne que la file lui envoie
# (un vérificateur posé sous une file plus ancienne que lui). Le staff peut la
# remettre à vérifier, donc la clôture l'attend.
TOOL_FAILURE_NOTE_PREFIXES = ("tool", "malformed_line")


def iso_week_key(utc_s):
    """La semaine ISO de l'instant `utc_s` (secondes UTC), année x 100 + semaine."""
    moment = datetime.datetime.fromtimestamp(int(utc_s), tz=datetime.timezone.utc)
    year, week, _ = moment.isocalendar()
    return year * WEEKS_PER_YEAR_FACTOR + week


def week_end_utc(week_key):
    """Les secondes UTC du lundi 00:00 qui suit la semaine `week_key`."""
    year, week = divmod(int(week_key), WEEKS_PER_YEAR_FACTOR)
    monday = datetime.datetime.combine(datetime.date.fromisocalendar(year, week, 1),
                                       datetime.time(), tzinfo=datetime.timezone.utc)
    return int(monday.timestamp()) + DAYS_PER_WEEK * SECONDS_PER_DAY


def ranked_points(score, already_this_week):
    """Les points d'une partie classée prouvée, sous le plafond de la semaine."""
    by_score = min(RANKED_MOST_POINTS_PER_RUN, int(score) // RANKED_SCORE_PER_POINT)
    room = RANKED_MOST_POINTS_PER_WEEK - int(already_this_week)
    return max(0, min(by_score, room))


# Ce que la clôture d'une semaine fait à l'instant donné.
CLOSE_WAIT = "wait"        # trop tôt, ou des verdicts attendus
CLOSE_NOW = "close"        # plus rien n'est attendu
CLOSE_FORCED = "forced"    # la limite est passée : ce qui attend n'y compte pas


def close_decision(week_key, now_utc, waiting_runs):
    """Clore la semaine de défi `week_key` maintenant, ou attendre."""
    end = week_end_utc(week_key)
    if now_utc < end + TICKET_LIFETIME_S + CLOSE_MARGIN_S:
        return CLOSE_WAIT
    if waiting_runs == 0:
        return CLOSE_NOW
    if now_utc >= end + CLOSE_LATEST_S:
        return CLOSE_FORCED
    return CLOSE_WAIT


@dataclass(frozen=True)
class ChallengeRun:
    """Une partie de défi prouvée, telle que la clôture la lit."""
    run_id: int
    user_id: int
    account_id: int
    ruleset: int
    arena: int
    class_id: int
    score: int
    survived_steps: int


@dataclass(frozen=True)
class Award:
    """Une ligne de `survivors_reward` à créer."""
    user_id: int
    account_id: int
    kind: int
    week: int
    run_id: int
    place: int
    points: int


def board_order(run):
    """L'ordre d'un tableau : score puis pas survécus décroissants, puis `run_id`."""
    return (-run.score, -run.survived_steps, run.run_id)


def place_points(place):
    """Les points de la place `place` au défi, 0 au-delà de la dernière payée."""
    for last_place, points in CHALLENGE_PLACE_POINTS:
        if place <= last_place:
            return points
    return 0


def challenge_awards(week_key, runs):
    """Les récompenses de la clôture de la semaine `week_key`, une par compte Moonlight."""
    boards = {}
    for run in runs:
        boards.setdefault((run.ruleset, run.arena, run.class_id), []).append(run)

    # Pour chaque compte Moonlight, sa meilleure place : (place, ordre de la
    # partie) le plus petit, donc à place égale la partie la mieux classée.
    best_place = {}
    for board_runs in boards.values():
        seen = set()
        place = 0
        for run in sorted(board_runs, key=board_order):
            if run.user_id in seen:
                continue
            seen.add(run.user_id)
            place += 1
            candidate = (place, board_order(run), run)
            held = best_place.get(run.user_id)
            if held is None or candidate[:2] < held[:2]:
                best_place[run.user_id] = candidate

    best_run = {}
    for run in runs:
        held = best_run.get(run.user_id)
        if held is None or board_order(run) < board_order(held):
            best_run[run.user_id] = run

    awards = []
    for user_id in sorted(best_place):
        place, _, run = best_place[user_id]
        points = place_points(place)
        if points > 0:
            awards.append(Award(user_id, run.account_id, KIND_CHALLENGE_PLACE, week_key,
                                run.run_id, place, points))
        else:
            played = best_run[user_id]
            awards.append(Award(user_id, played.account_id, KIND_CHALLENGE_PLAYED, week_key,
                                played.run_id, 0, CHALLENGE_PLAYED_POINTS))
    return awards


def ranked_reward_sql(run_id, week_key, points, now_utc):
    """L'insertion de la récompense d'une partie classée, à jouer dans la transaction
    de son verdict : rien si la partie n'est pas prouvée, pas classée, ou déjà payée."""
    run_id = int(run_id)
    return (
        "INSERT IGNORE INTO `survivors_reward` (`user_id`, `account_id`, `kind`, `week`, "
        "`run_id`, `ranked_run_id`, `challenge_week`, `place`, `points`, `created_at`) "
        f"SELECT `user_id`, `account_id`, {KIND_RANKED}, {int(week_key)}, `run_id`, `run_id`, "
        f"NULL, 0, {int(points)}, {int(now_utc)} FROM `survivors_run` "
        f"WHERE `run_id` = {run_id} AND `verified` = 1 AND `board` = {BOARD_RANKED}; ")


def close_sql(week_key, awards, now_utc):
    """La clôture d'une semaine et ses récompenses, d'un seul tenant. L'insertion de
    la semaine close échoue si elle l'est déjà, et la transaction tombe avec elle."""
    parts = ["START TRANSACTION; ",
             "INSERT INTO `survivors_challenge_close` (`week`, `closed_at`) "
             f"VALUES ({int(week_key)}, {int(now_utc)}); "]
    for award in awards:
        parts.append(
            "INSERT INTO `survivors_reward` (`user_id`, `account_id`, `kind`, `week`, "
            "`run_id`, `ranked_run_id`, `challenge_week`, `place`, `points`, `created_at`) "
            f"VALUES ({int(award.user_id)}, {int(award.account_id)}, {int(award.kind)}, "
            f"{int(award.week)}, {int(award.run_id)}, NULL, {int(award.week)}, "
            f"{int(award.place)}, {int(award.points)}, {int(now_utc)}); ")
    parts.append("COMMIT;")
    return "".join(parts)
