"""Suivi d'une bâtisse de main lancée hors de MoonlightAdmin, par un agent.

`.claude/skills/batir-et-tester/build_main.py` du dépôt moonclient tient deux
fichiers dans `.claude/worktrees/.postes/` :

  - build_main.json : son numéro de processus, ses étapes, celle en cours et
    l'état (en_cours, reussi, echec) ;
  - derniere_batisse_main.log : la sortie des étapes, remise à zéro à chaque
    bâtisse, avec les mêmes lignes de chaîne que le panneau « Build client ».

L'état final s'écrit APRÈS la dernière ligne du journal : lire l'état d'abord,
le journal ensuite, ne perd donc jamais la fin.
"""
import json
import os
import re
import subprocess
import sys
from dataclasses import dataclass, field

from tables_panel import NO_WINDOW, decode_line

STATE_DIR = os.path.join(".claude", "worktrees", ".postes")
STATE_FILE = "build_main.json"
LOG_FILE = "derniere_batisse_main.log"
RUNNING, SUCCEEDED, FAILED = "en_cours", "reussi", "echec"
INTERRUPTED = "interrompu"   # déduit ici : le processus est mort sans conclure
READ_BYTES = 64 * 1024       # par relevé : un long journal ne gèle pas la fenêtre
RESULT_RE = re.compile(r"^   .+ : code (-?\d+)  \(")

PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
STILL_ACTIVE = 259
ERROR_ACCESS_DENIED = 5
FILETIME_PER_SECOND = 10_000_000
FILETIME_UNIX_EPOCH_S = 11_644_473_600
START_TOLERANCE_S = 2


def process_running(pid, started_at):
    """Vrai si `pid` tourne et existait déjà à `started_at`. Windows redonne les
    numéros : un processus né après la bâtisse n'est pas elle."""
    if sys.platform != "win32":
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return False
        except PermissionError:
            pass
        return True
    import ctypes
    from ctypes import wintypes
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.OpenProcess.restype = wintypes.HANDLE
    kernel32.OpenProcess.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
    kernel32.GetExitCodeProcess.argtypes = (wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD))
    kernel32.GetProcessTimes.argtypes = (wintypes.HANDLE,) + (ctypes.POINTER(wintypes.FILETIME),) * 4
    kernel32.CloseHandle.argtypes = (wintypes.HANDLE,)
    handle = kernel32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, False, pid)
    if not handle:
        return ctypes.get_last_error() == ERROR_ACCESS_DENIED
    try:
        code = wintypes.DWORD()
        if kernel32.GetExitCodeProcess(handle, ctypes.byref(code)) and code.value != STILL_ACTIVE:
            return False
        times = [wintypes.FILETIME() for _ in range(4)]
        if not kernel32.GetProcessTimes(handle, *(ctypes.byref(t) for t in times)):
            return True
        ticks = (times[0].dwHighDateTime << 32) | times[0].dwLowDateTime
        created_at = ticks / FILETIME_PER_SECOND - FILETIME_UNIX_EPOCH_S
        return created_at <= started_at + START_TOLERANCE_S
    finally:
        kernel32.CloseHandle(handle)


def read_state(repo):
    """L'état de la dernière bâtisse d'agent, ou None (absent, illisible)."""
    try:
        with open(os.path.join(repo, STATE_DIR, STATE_FILE), encoding="utf-8") as f:
            raw = json.load(f)
        state = {"pid": int(raw["pid"]), "started_at": float(raw["debut"]),
                 "steps": [str(s) for s in raw["etapes"]], "step": int(raw["etape"]),
                 "status": str(raw["etat"])}
    except (OSError, ValueError, KeyError, TypeError):
        return None
    if state["status"] == RUNNING and not process_running(state["pid"], state["started_at"]):
        state["status"] = INTERRUPTED
    return state


def run_id(state):
    return (state["pid"], state["started_at"]) if state else None


def tag_of(line):
    """Couleur d'une ligne de chaîne ; None pour la sortie d'un outil."""
    if line.startswith("══ ÉCHEC"):
        return "fail"
    if line.startswith("══ Réussi"):
        return "ok"
    if line.startswith("══ "):
        return "step"
    if line.startswith("── "):
        return "cmd"
    result = RESULT_RE.match(line)
    if result:
        return "ok" if result.group(1) == "0" else "fail"
    return None


@dataclass
class Update:
    lines: list = field(default_factory=list)
    status: str = ""       # état de la bâtisse suivie, "" si aucune
    label: str = ""        # « Build  (1/2) »
    ended: bool = False    # vrai une seule fois, quand tout est lu


class AgentBuildFollower:
    def __init__(self, repo):
        """Une bâtisse déjà finie au lancement de l'outil ne se rejoue pas ;
        une bâtisse en cours, si."""
        state = read_state(repo)
        self._done = run_id(state) if state and state["status"] != RUNNING else None
        self._current = None
        self._offset = 0

    def running(self, repo):
        state = read_state(repo)
        return bool(state) and state["status"] == RUNNING

    def poll(self, repo):
        state = read_state(repo)
        if state is None or run_id(state) == self._done:
            return Update()
        if run_id(state) != self._current:
            self._current, self._offset = run_id(state), 0
        final = state["status"] != RUNNING
        lines, at_end = self._read(repo, final)
        count = len(state["steps"])
        step = min(max(state["step"], 0), max(count - 1, 0))
        label = f"{state['steps'][step]}  ({step + 1}/{count})" if count else ""
        ended = final and at_end
        if ended:
            self._done = self._current
        return Update(lines, state["status"], label, ended)

    def _read(self, repo, final):
        """(lignes neuves, vrai si le journal est épuisé). Une ligne encore
        incomplète attend le relevé suivant, sauf quand tout est écrit."""
        try:
            with open(os.path.join(repo, STATE_DIR, LOG_FILE), "rb") as f:
                f.seek(self._offset)
                chunk = f.read(READ_BYTES)
        except OSError:
            return [], True
        at_end = len(chunk) < READ_BYTES
        cut = chunk.rfind(b"\n") + 1
        # Une ligne plus longue qu'un relevé (cut nul) se rend par morceaux.
        if not (final and at_end) and (cut or at_end):
            chunk = chunk[:cut]
        self._offset += len(chunk)
        raws = chunk.split(b"\n")
        if not raws[-1]:
            raws.pop()
        return [decode_line(raw).rstrip("\r") for raw in raws], at_end

    def stop(self, repo):
        """Arrête la bâtisse ET ses descendants. Vrai si elle tournait."""
        state = read_state(repo)
        if not state or state["status"] != RUNNING:
            return False
        if sys.platform == "win32":
            subprocess.call(["taskkill", "/T", "/F", "/PID", str(state["pid"])],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                            creationflags=NO_WINDOW)
        else:
            os.kill(state["pid"], 15)
        return True


def _self_test():
    import tempfile
    import time
    with tempfile.TemporaryDirectory() as repo:
        os.makedirs(os.path.join(repo, STATE_DIR))
        log = os.path.join(repo, STATE_DIR, LOG_FILE)
        begun = time.time()

        def publish(status, step=0, pid=None, started_at=None):
            with open(os.path.join(repo, STATE_DIR, STATE_FILE), "w", encoding="utf-8") as f:
                json.dump({"pid": pid or os.getpid(), "debut": started_at or begun,
                           "etapes": ["Build", "Symboles"], "etape": step, "etat": status}, f)

        def append(data):
            with open(log, "ab") as f:
                f.write(data)

        follower = AgentBuildFollower(repo)
        assert follower.poll(repo) == Update(), "aucun fichier"
        append("══ chaîne\r\na.cpp\r\nligne cou".encode())
        publish(RUNNING)
        update = follower.poll(repo)
        assert update.lines == ["══ chaîne", "a.cpp"] and update.label == "Build  (1/2)", update
        append("pée\r\n\r\n══ fin".encode())
        update = follower.poll(repo)
        assert update.lines == ["ligne coupée", ""] and not update.ended, update
        publish(SUCCEEDED, 1)
        update = follower.poll(repo)
        assert update.lines == ["══ fin"] and update.ended and update.status == SUCCEEDED, update
        assert follower.poll(repo) == Update(), "une fin ne s'annonce qu'une fois"
        assert AgentBuildFollower(repo).poll(repo) == Update(), "finie avant le lancement"

        # Une nouvelle bâtisse se relit depuis le début, même plus longue qu'un relevé.
        begun += 1
        with open(log, "wb") as f:
            f.write(b"x" * 99 + b"\n" + b"y" * (READ_BYTES + 10) + b"\nfin\n")
        publish(FAILED)
        got, ended = [], False
        for _ in range(9):
            update = follower.poll(repo)
            got += update.lines
            ended = ended or update.ended
        assert ended and got[0] == "x" * 99 and got[-1] == "fin", len(got)
        assert sum(map(len, got)) == 99 + READ_BYTES + 10 + 3

        # Un numéro redonné à un processus plus jeune n'est pas la bâtisse.
        if sys.platform == "win32":
            publish(RUNNING, started_at=1000.0)
            assert read_state(repo)["status"] == INTERRUPTED
        child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"])
        begun = time.time()
        publish(RUNNING, pid=child.pid)
        assert follower.running(repo) and follower.stop(repo)
        child.wait(10)
        assert read_state(repo)["status"] == INTERRUPTED and not follower.stop(repo)
    assert [tag_of(t) for t in ("══ Réussi  (1 s)", "══ ÉCHEC à « B »", "══ chaîne", "── Build  > x",
                               "   Build : code 0  (1.0 s)", "   Build : code 1  (1.0 s)", "a.cpp")] \
        == ["ok", "fail", "step", "cmd", "ok", "fail", None]
    print("agent_build : essais réussis")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        _self_test()
