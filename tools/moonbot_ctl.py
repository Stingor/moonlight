#!/usr/bin/env python3
"""Pilotage de Moon-Bot pour l'onglet « Moonbot » de MoonlightAdmin.

Tourne sur pc-serv, dans le dépôt, avec le Python du service :

    tools/.venv/bin/python tools/moonbot_ctl.py <commande> [options]

Chaque commande écrit UNE ligne JSON sur stdout ; une erreur sort en
{"error": "..."} avec le code 1. Ce qui s'écrit (prompt, réglages, notes)
arrive par stdin, en UTF-8 : rien ne passe par la ligne de commande, que ps
montre et que le shell découpe.

    config            réglages en vigueur, prompt et notes, ceux du code aussi
    status [--limit]  service, statut du PNJ, file, dernières requêtes, habitués
    set-env           stdin : {"CLÉ": "valeur" ou null} -> moonbot.env
    set-prompt        stdin : le prompt maître -> moonbot_prompt.txt
    reset-prompt      efface moonbot_prompt.txt : le prompt du code reprend
    set-figures       stdin : {"pseudo": "note"} -> moonbot_figures.json
    reset-figures     efface moonbot_figures.json
    set-status        stdin : {"online": 0|1|2, "note": "..."} -> chatbot_status
    forget            stdin : un pseudo par ligne, ou « * » : conversations oubliées
    purge-errors      efface de chatbot_queue les requêtes en erreur

Le service relit à chaud ce qui s'écrit ici (voir _hot_reload).
"""
import argparse
import datetime
import json
import os
import subprocess
import sys
import time

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS_DIR)

import moonbot_settings as ms  # noqa: E402

DEFAULT_RECENT_LIMIT = 40
RECENT_LIMIT_MAX = 500
REGULARS_LIMIT = 25
# chatbot_status.online : ce que le PNJ en fait (moon/moonbot.npc).
NPC_STATES = {0: "hors ligne", 1: "en ligne", 2: "AFK"}
NOTE_MAX_CHARS = 500
SERVICE_PATTERN = "tools/moonbot_service.py"


class CtlError(Exception):
    pass


def tools_path(name):
    return os.path.join(TOOLS_DIR, name)


def read_stdin():
    return sys.stdin.buffer.read().decode("utf-8")


def write_atomic(path, text):
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    os.replace(tmp, path)


def remove_if_present(path):
    try:
        os.remove(path)
        return True
    except FileNotFoundError:
        return False


def read_text(path):
    try:
        with open(path, encoding="utf-8") as f:
            return f.read()
    except FileNotFoundError:
        return None


def service_module():
    """moonbot_service, importé sans le lancer : ses défauts, sa base."""
    import moonbot_service
    return moonbot_service


def jsonable(value):
    if isinstance(value, (datetime.datetime, datetime.date)):
        return value.isoformat(sep=" ")
    if isinstance(value, bytes):
        return value.decode("utf-8", "replace")
    return value


# ---- config -------------------------------------------------------------------
def cmd_config(_args):
    gs = service_module()
    env_text = read_text(tools_path(ms.ENV_FILE)) or ""
    env = ms.parse_env_text(env_text)
    errors = []
    values = ms.tunable_values(env, on_error=errors.append, tunables=ms.TUNABLES + ms.NPC_TUNABLES)
    prompt = (read_text(tools_path(ms.PROMPT_FILE)) or "").strip()
    figures_text = read_text(tools_path(ms.FIGURES_FILE))
    figures, figures_error = None, ""
    if figures_text is not None:
        try:
            figures = ms.parse_figures(figures_text)
        except ValueError as exc:
            figures_error = str(exc)
    return {
        "values": values,
        "explicit": sorted(k for k in env if k in ms.TUNABLE_BY_KEY),
        "env_errors": errors,
        "prompt": prompt or gs.DEFAULT_SYSTEM_PROMPT,
        "prompt_source": ms.PROMPT_FILE if prompt else "code",
        "default_prompt": gs.DEFAULT_SYSTEM_PROMPT,
        "figures": figures if figures is not None else gs.DEFAULT_FIGURE_NOTES,
        "figures_source": ms.FIGURES_FILE if figures is not None else "code",
        "figures_error": figures_error,
        "default_figures": gs.DEFAULT_FIGURE_NOTES,
    }


# ---- status -------------------------------------------------------------------
def service_pids():
    try:
        done = subprocess.run(["pgrep", "-f", SERVICE_PATTERN], capture_output=True, text=True, check=False)
    except OSError:
        return []
    return [int(p) for p in done.stdout.split() if p.isdigit() and int(p) != os.getpid()]


def read_state():
    text = read_text(tools_path(ms.STATE_FILE))
    if text is None:
        return None
    try:
        state = json.loads(text)
    except ValueError:
        return None
    state["age_s"] = time.time() - state.get("written_at", 0)
    return state


def db_connect(gs):
    import pymysql
    return pymysql.connect(**gs.DB_CONFIG)


def cmd_status(args):
    gs = service_module()
    limit = max(1, min(args.limit, RECENT_LIMIT_MAX))
    env = ms.parse_env_text(read_text(tools_path(ms.ENV_FILE)) or "")
    result = {"pids": service_pids(), "state": read_state(), "npc": None,
              "blank_mode": ms.tunable_values(env)["BLANK_MODE"],
              "queue": {}, "recent": [], "regulars": [], "db_error": ""}
    try:
        conn = db_connect(gs)
    except Exception as exc:  # noqa: BLE001 - la base injoignable se montre, elle ne plante pas
        result["db_error"] = str(exc)
        return result
    wire = gs._from_wire
    try:
        with conn.cursor() as cur:
            cur.execute("SELECT online, resume_at, note FROM chatbot_status WHERE id=1")
            row = cur.fetchone()
            if row:
                result["npc"] = {"online": int(row["online"]), "label": NPC_STATES.get(int(row["online"]), "?"),
                                 "note": row["note"] or "", "resume_at": jsonable(row["resume_at"])}
            cur.execute("SELECT status, COUNT(*) AS n FROM chatbot_queue GROUP BY status")
            result["queue"] = {r["status"]: int(r["n"]) for r in cur.fetchall()}
            cur.execute("SELECT id, player, message, player_ctx, response, status, created_at "
                        "FROM chatbot_queue ORDER BY id DESC LIMIT %s", (limit,))
            result["recent"] = [{"id": r["id"], "player": wire(r["player"]), "message": wire(r["message"]),
                                 "context": r["player_ctx"] or "", "response": wire(r["response"] or ""),
                                 "status": r["status"], "created_at": jsonable(r["created_at"])}
                                for r in cur.fetchall()]
            try:
                cur.execute("SELECT player, message_count, first_seen, last_seen FROM chatbot_memory "
                            "ORDER BY last_seen DESC LIMIT %s", (REGULARS_LIMIT,))
                result["regulars"] = [{k: jsonable(v) for k, v in r.items()} for r in cur.fetchall()]
            except Exception:  # noqa: BLE001 - table absente d'une base plus ancienne
                result["regulars"] = []
    finally:
        conn.close()
    return result


# ---- écritures ----------------------------------------------------------------
def cmd_set_env(_args):
    changes = json.loads(read_stdin())
    if not isinstance(changes, dict) or not all(v is None or isinstance(v, str) for v in changes.values()):
        raise CtlError("un objet JSON {clé: texte ou null} est attendu")
    errors = ms.validate_changes(changes)
    if errors:
        raise CtlError("; ".join(errors))
    path = tools_path(ms.ENV_FILE)
    text = read_text(path)
    if text is None:
        raise CtlError(f"{ms.ENV_FILE} absent : le service n'a pas de configuration à modifier")
    updated = ms.update_env_text(text, changes)
    errors = ms.conflicts(ms.tunable_values(ms.parse_env_text(updated), tunables=ms.NPC_TUNABLES))
    if errors:
        raise CtlError("; ".join(errors))
    write_atomic(path, updated)
    return {"written": sorted(changes)}


def cmd_set_prompt(_args):
    prompt = read_stdin().strip()
    if not prompt:
        raise CtlError("prompt vide : « reset-prompt » rétablit celui du code")
    write_atomic(tools_path(ms.PROMPT_FILE), prompt + "\n")
    return {"chars": len(prompt), "missing_canaries": ms.missing_canaries(prompt)}


def cmd_reset_prompt(_args):
    return {"removed": remove_if_present(tools_path(ms.PROMPT_FILE))}


def cmd_set_figures(_args):
    figures = ms.parse_figures(read_stdin())
    write_atomic(tools_path(ms.FIGURES_FILE), json.dumps(figures, ensure_ascii=False, indent=2) + "\n")
    return {"count": len(figures)}


def cmd_reset_figures(_args):
    return {"removed": remove_if_present(tools_path(ms.FIGURES_FILE))}


def cmd_set_status(_args):
    gs = service_module()
    data = json.loads(read_stdin())
    online = data.get("online")
    if online not in NPC_STATES:
        raise CtlError(f"online doit valoir {', '.join(map(str, NPC_STATES))}")
    note = str(data.get("note", ""))[:NOTE_MAX_CHARS]
    conn = db_connect(gs)
    try:
        with conn.cursor() as cur:
            cur.execute("INSERT INTO chatbot_status (id, online, note) VALUES (1, %s, %s) "
                        "ON DUPLICATE KEY UPDATE online=%s, note=%s", (online, note, online, note))
        conn.commit()
    finally:
        conn.close()
    return {"online": online, "label": NPC_STATES[online]}


def cmd_forget(_args):
    names = [line.strip() for line in read_stdin().splitlines() if line.strip()]
    if not names:
        raise CtlError("aucun pseudo")
    if not service_pids():
        raise CtlError("le service ne tourne pas : sa mémoire est déjà vide")
    path = tools_path(ms.FORGET_FILE)
    # Une demande pas encore consommée s'additionne à la nouvelle.
    previous = read_text(path) or ""
    write_atomic(path, previous + "".join(n + "\n" for n in names))
    return {"queued": names}


def cmd_purge_errors(_args):
    gs = service_module()
    conn = db_connect(gs)
    try:
        with conn.cursor() as cur:
            count = cur.execute("DELETE FROM chatbot_queue WHERE status='error'")
        conn.commit()
    finally:
        conn.close()
    return {"deleted": count}


COMMANDS = {
    "config": cmd_config,
    "status": cmd_status,
    "set-env": cmd_set_env,
    "set-prompt": cmd_set_prompt,
    "reset-prompt": cmd_reset_prompt,
    "set-figures": cmd_set_figures,
    "reset-figures": cmd_reset_figures,
    "set-status": cmd_set_status,
    "forget": cmd_forget,
    "purge-errors": cmd_purge_errors,
}


def main():
    parser = argparse.ArgumentParser(description="Pilotage de Moon-Bot (onglet Moonbot de MoonlightAdmin).")
    parser.add_argument("command", choices=sorted(COMMANDS))
    parser.add_argument("--limit", type=int, default=DEFAULT_RECENT_LIMIT,
                        help="status : nombre de requêtes récentes")
    args = parser.parse_args()
    try:
        result = COMMANDS[args.command](args)
    except (CtlError, ValueError, OSError) as exc:
        emit({"error": str(exc)})
        return 1
    except Exception as exc:  # noqa: BLE001 - la base, pymysql : le message vaut mieux qu'une pile
        emit({"error": f"{type(exc).__name__} : {exc}"})
        return 1
    emit(result)
    return 0


def emit(data):
    """Une ligne JSON en UTF-8, quelle que soit la locale : sous ssh sans
    terminal, stdout peut être en ASCII."""
    line = json.dumps(data, ensure_ascii=False, default=jsonable) + "\n"
    sys.stdout.buffer.write(line.encode("utf-8"))
    sys.stdout.flush()


if __name__ == "__main__":
    sys.exit(main())
