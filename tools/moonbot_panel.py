"""Page « Moonbot » de MoonlightAdmin : Moon-Bot, son caractère et sa machine.

En tête, l'état d'un coup d'œil : le service sur pc-serv (et ses boutons
./start), ce qu'il publie de lui-même (modèle, prompt en vigueur, réponses,
erreurs, latence), le statut du PNJ en jeu et la file chatbot_queue. Le « Mode
blank » s'y bascule d'un clic : le bot ne reçoit plus que le prompt maître et
le message du joueur.

Puis des sous-onglets :

  - Prompt maître : le prompt du bot, édité et enregistré sur pc-serv
    (tools/moonbot_prompt.txt). Le service le reprend à chaud, sans
    redémarrer ni oublier les conversations. « Rétablir » rend celui du code.
  - Notes d'identité : ce que le bot se rappelle quand une personne citée
    par le prompt lui écrit elle-même.
  - Réglages : les valeurs de moonbot.env que le service relit à chaud
    (échantillonnage, longueur, anti-radotage, mémoire). Les secrets n'y
    sont pas.
  - Conversations : les dernières requêtes et leurs réponses, ce que le bot a
    en mémoire, les habitués ; oublier un joueur ou tout le monde.
  - Bac à sable et LM Studio : voir moonbot_lmstudio.py.
  - Journal du bot : la console du service, en direct.

Tout ce qui touche pc-serv passe par ssh et tools/moonbot_ctl.py, avec le
compte et le dépôt de la page « Serveur (SSH) ».
"""
import json
import queue
import shlex
import subprocess
import sys
import threading
import time
import tkinter as tk
from tkinter import filedialog, messagebox, scrolledtext, ttk

import moonbot_settings as ms
from log_panel import clean_line
from moonbot_lmstudio import LmStudioTab, SandboxTab, StreamConsole
from ssh_panel import START_ACTIONS, start_command
from tables_panel import NO_WINDOW, ProcessRunner
from tabs_host import PageSpec

SETTINGS_SECTION = "moonbot"
PAGE = PageSpec("moonbot", "Moonbot", "Moonlight - Moon-Bot", 860, 640)
SERVICE = "moonbot"
CTL_SCRIPT = "tools/moonbot_ctl.py"
CTL_PYTHON = "tools/.venv/bin/python"
CTL_MISSING = f"{CTL_SCRIPT} absent sur pc-serv : git pull dans la page Serveur (SSH)."
CTL_TIMEOUT_S = 30
DRAIN_MS = 150
DEFAULT_POLL_S = 10
MIN_POLL_S = 3
MS_PER_S = 1000
# Au-delà, l'état publié par le service est jugé figé : il l'écrit toutes les
# cinq secondes.
STATE_STALE_S = 30
RECENT_LIMIT = 80
# Un token vaut environ quatre caractères en anglais, un peu moins en français.
CHARS_PER_TOKEN = 3.5
NPC_CHOICES = (("en ligne", 1), ("AFK", 2), ("hors ligne", 0))
NPC_LABEL_BY_STATE = {state: label for label, state in NPC_CHOICES}
LOG_TAIL_LINES = 300
SECONDS_PER_MINUTE = 60
SECONDS_PER_HOUR = 3600
# Zones de texte et toile, que le thème ttk de la console ne colore pas ;
# les teintes sombres sont celles de DARK dans admin_gui.py.
THEME_COLORS = {
    False: {"bg": "SystemButtonFace" if sys.platform == "win32" else "#d9d9d9", "field": "white",
            "fg": "black", "select": "#cce4f7"},
    True: {"bg": "#2b2b2b", "field": "#1e1e1e", "fg": "#ddd", "select": "#2f5d8a"},
}
STATUS_COLORS = {"ok": "#2a2", "fail": "#c33", "warn": "#c80", "idle": "#888"}


def ctl_shell(command, limit=None):
    extra = f" --limit {limit}" if limit else ""
    return (f"if [ -f {CTL_SCRIPT} ]; then {CTL_PYTHON} {CTL_SCRIPT} {shlex.quote(command)}{extra}; "
            f"else echo {shlex.quote(json.dumps({'error': CTL_MISSING}))}; exit 1; fi")


def parse_ctl_output(code, stdout, stderr):
    """Le dict JSON qu'écrit moonbot_ctl.py (sa dernière ligne), ou une
    RuntimeError qui dit pourquoi on n'en a pas."""
    lines = [line for line in stdout.decode("utf-8", "replace").splitlines() if line.strip()]
    if lines:
        try:
            data = json.loads(lines[-1])
        except ValueError:
            data = None
        if isinstance(data, dict):
            if "error" in data:
                raise RuntimeError(data["error"])
            return data
    detail = stderr.decode("utf-8", "replace").strip().splitlines()
    raise RuntimeError(detail[-1] if detail else f"ssh a rendu le code {code} sans réponse")


def duration_label(seconds):
    seconds = int(seconds)
    if seconds < SECONDS_PER_MINUTE:
        return f"{seconds} s"
    if seconds < SECONDS_PER_HOUR:
        return f"{seconds // SECONDS_PER_MINUTE} min"
    return f"{seconds // SECONDS_PER_HOUR} h {seconds % SECONDS_PER_HOUR // SECONDS_PER_MINUTE:02d}"


class TunablesForm:
    """Un onglet de réglages de moonbot.env, groupés, avec ce qui diffère de
    pc-serv marqué ligne à ligne. `save(changes)` reçoit {clé: texte ou None}."""

    def __init__(self, tabs, tunables, groups, save, say):
        self.tunables = tunables
        self._save, self._say = save, say
        outer = self.frame = ttk.Frame(tabs)
        canvas = self.canvas = tk.Canvas(outer, highlightthickness=0)
        scroll = ttk.Scrollbar(outer, orient="vertical", command=canvas.yview)
        inner = ttk.Frame(canvas)
        inner.bind("<Configure>", lambda _e: canvas.configure(scrollregion=canvas.bbox("all")))
        window = canvas.create_window((0, 0), window=inner, anchor="nw")
        canvas.bind("<Configure>", lambda e: canvas.itemconfigure(window, width=e.width))
        canvas.configure(yscrollcommand=scroll.set)
        bar = ttk.Frame(outer)
        bar.pack(side="bottom", fill="x", padx=6, pady=4)
        scroll.pack(side="right", fill="y")
        canvas.pack(side="left", fill="both", expand=True)
        ttk.Button(bar, text="Enregistrer (pris à chaud)", command=self.save).pack(side="right")
        ttk.Button(bar, text="Annuler les modifications", command=self.revert).pack(side="right", padx=4)
        ttk.Button(bar, text="Tout aux défauts", command=self.to_defaults).pack(side="right")
        self.summary = ttk.Label(bar, text="", anchor="w")
        self.summary.pack(side="left", fill="x", expand=True)

        self.vars = {}
        self._marks = {}
        self._server_values = {}
        used = {t.group for t in tunables}
        for group in (g for g in groups if g in used):
            box = ttk.LabelFrame(inner, text=group)
            box.pack(fill="x", padx=6, pady=4)
            box.columnconfigure(3, weight=1)
            for row, tunable in enumerate(t for t in tunables if t.group == group):
                var = tk.StringVar()
                var.trace_add("write", lambda *_: self.check())
                self.vars[tunable.key] = var
                ttk.Label(box, text=tunable.label).grid(row=row, column=0, padx=4, pady=2, sticky="w")
                if tunable.kind == ms.KIND_CHOICE:
                    widget = ttk.Combobox(box, textvariable=var, values=tunable.choices, state="readonly", width=12)
                else:
                    width = 44 if tunable.kind == ms.KIND_TEXT else 10
                    widget = ttk.Entry(box, textvariable=var, width=width)
                widget.grid(row=row, column=1, padx=4, sticky="w")
                bounds = (f"  [{tunable.minimum} – {tunable.maximum}]"
                          if tunable.minimum is not None else "")
                mark = ttk.Label(box, text="", width=2)
                mark.grid(row=row, column=2)
                self._marks[tunable.key] = mark
                ttk.Label(box, text=f"{tunable.help}  (défaut {tunable.default!r}{bounds}, {tunable.key})",
                          foreground="#888", wraplength=520, justify="left").grid(
                    row=row, column=3, padx=4, sticky="w")

    def fill(self, values):
        """Les valeurs de pc-serv. Un dépôt plus ancien là-bas ne connaît pas
        tous les réglages : rien ne s'édite alors."""
        if all(t.key in values for t in self.tunables):
            self._server_values = {t.key: t.format(values[t.key]) for t in self.tunables}
        else:
            self._server_values = {}
        self.revert()

    def revert(self):
        for key, text in self._server_values.items():
            self.vars[key].set(text)
        self.check()

    def to_defaults(self):
        for tunable in self.tunables:
            self.vars[tunable.key].set(tunable.format(tunable.default))
        self.check()

    def changes(self):
        """{clé: texte ou None} de ce qui diffère de pc-serv ; None : retour au
        défaut, l'affectation sort de moonbot.env."""
        changes = {}
        for tunable in self.tunables:
            text = self.vars[tunable.key].get().strip()
            if text == self._server_values.get(tunable.key):
                continue
            try:
                is_default = tunable.parse(text) == tunable.default
            except ValueError:
                is_default = False
            changes[tunable.key] = None if is_default else text
        return changes

    def values(self):
        """{clé: valeur} du formulaire, ou None si l'un des champs ne se lit pas."""
        values = {}
        for tunable in self.tunables:
            try:
                values[tunable.key] = tunable.parse(self.vars[tunable.key].get())
            except ValueError:
                return None
        return values

    def errors(self):
        return ms.validate_changes(self.changes()) or ms.conflicts(self.values() or {})

    def check(self):
        if not self._server_values:
            self.summary.config(text="pas lu : pc-serv n'a pas ces réglages. « git pull » là-bas, puis ↻ en haut de la page",
                                foreground=STATUS_COLORS["warn"])
            return
        changes, errors = self.changes(), self.errors()
        bad = {e.split(" :")[0] for e in errors}
        for key, mark in self._marks.items():
            mark.config(text="✗" if key in bad else ("•" if key in changes else ""),
                        foreground=STATUS_COLORS["fail"] if key in bad else STATUS_COLORS["warn"])
        if errors:
            self.summary.config(text="; ".join(errors), foreground=STATUS_COLORS["fail"])
        elif changes:
            self.summary.config(text=f"{len(changes)} réglage(s) modifié(s), pas encore enregistré(s)",
                                foreground=STATUS_COLORS["warn"])
        else:
            self.summary.config(text="identique à pc-serv", foreground=STATUS_COLORS["idle"])

    def save(self):
        if not self._server_values:
            self._say("Réglages de pc-serv pas lus : rien n'est enregistré. ↻ les relit.", "fail")
            return
        changes, errors = self.changes(), self.errors()
        if errors:
            self._say("; ".join(errors), "fail")
        elif not changes:
            self._say("Aucun réglage modifié.")
        else:
            self._save(changes)


class MoonbotWindow:
    """Page « Moonbot » (tabs_host.py), construite à sa première apparition."""

    def __init__(self, root, host, settings, bind_copy_menu, ssh_window):
        self.root = root
        self.host = host
        self.settings = settings
        self.ssh = ssh_window
        self._bind_copy_menu = bind_copy_menu
        self._results = queue.Queue()
        self._dark = False
        self._config = None          # dernière réponse de « config »
        self._figures = {}           # notes d'identité éditées
        self._poll_job = None
        self._status_inflight = False
        self._shown = False
        self.poll_s = self._read_poll(settings.get(SETTINGS_SECTION, "intervalle_s", str(DEFAULT_POLL_S)))
        self.autolog_var = tk.BooleanVar(value=settings.get_bool(SETTINGS_SECTION, "journal_auto", True))
        self.win = None

    @staticmethod
    def _read_poll(text):
        try:
            return max(MIN_POLL_S, int(text))
        except ValueError:
            return DEFAULT_POLL_S

    def settings_data(self):
        data = {"intervalle_s": self.poll_s, "journal_auto": self.autolog_var.get()}
        if self.win is not None:
            data.update(self.lmstudio.settings_data())
            data.update(self.sandbox.settings_data())
            data["onglet"] = self.tabs.index(self.tabs.select())
        return data

    def show(self):
        self.host.reveal(PAGE.key)

    def on_page_shown(self):
        first = self.win is None
        if first:
            self._build()
        self._shown = True
        if first or self._config is None:
            self.load_config()
        self._poll_status()
        self.lmstudio.on_shown()
        if self.autolog_var.get() and not self._log_runner.busy:
            self._toggle_log()

    def on_page_hidden(self):
        self._shown = False
        if self._poll_job is not None:
            self.win.after_cancel(self._poll_job)
            self._poll_job = None

    def close(self):
        """À la fermeture de MoonlightAdmin : les processus suivis s'arrêtent."""
        if self.win is not None:
            self.lmstudio.stop()
            self._log_runner.stop()

    # ---- moonbot_ctl par ssh -------------------------------------------------
    def _ctl(self, command, on_result, payload=None, limit=None):
        """Lance `command` de moonbot_ctl.py ; `on_result(dict ou Exception)`
        revient dans le fil de Tk."""
        argv = self.ssh.ssh_argv(ctl_shell(command, limit))
        data = payload.encode("utf-8") if payload is not None else b""

        def worker():
            try:
                done = subprocess.run(argv, input=data, capture_output=True, timeout=CTL_TIMEOUT_S,
                                      creationflags=NO_WINDOW)
                result = parse_ctl_output(done.returncode, done.stdout, done.stderr)
            except (OSError, subprocess.TimeoutExpired, RuntimeError) as exc:
                result = exc
            self._results.put((on_result, result))

        threading.Thread(target=worker, daemon=True).start()

    def _drain(self):
        try:
            while True:
                on_result, result = self._results.get_nowait()
                on_result(result)
        except queue.Empty:
            pass
        self._drain_log()
        self.win.after(DRAIN_MS, self._drain)

    def _say(self, text, level="idle"):
        self.message_lbl.config(text=f"{time.strftime('%H:%M:%S')}  {text}", foreground=STATUS_COLORS[level])

    # ---- construction ---------------------------------------------------------
    def _build(self):
        self.win = self.host.body(PAGE.key)
        self._build_header()
        self.tabs = ttk.Notebook(self.win)
        self.tabs.pack(fill="both", expand=True, padx=6, pady=(2, 6))
        self._build_prompt_tab()
        self._build_figures_tab()
        self._build_tunables_tabs()
        self._build_conversations_tab()
        self.sandbox = SandboxTab(self.tabs, self.settings, SETTINGS_SECTION, self._bind_copy_menu,
                                  get_prompt=lambda: self.prompt_text.get("1.0", "end").strip(),
                                  get_tunables=self.tunables.values)
        self.tabs.add(self.sandbox.frame, text="Bac à sable")
        self.lmstudio = LmStudioTab(self.tabs, self.settings, SETTINGS_SECTION, self._bind_copy_menu)
        self.tabs.add(self.lmstudio.frame, text="LM Studio")
        self._build_log_tab()
        try:
            self.tabs.select(int(self.settings.get(SETTINGS_SECTION, "onglet", "0")))
        except (ValueError, tk.TclError):
            pass
        self._paint_theme()
        self.win.after(DRAIN_MS, self._drain)

    # ---- thème ----------------------------------------------------------------
    def set_theme(self, dark):
        """Appelé par la console à chaque bascule clair/sombre : le thème ttk ne
        touche pas les zones de texte ni la toile des Réglages."""
        self._dark = dark
        self._paint_theme()

    def _paint_theme(self):
        if self.win is None:
            return
        colors = THEME_COLORS[self._dark]
        for widget in (self.prompt_text, self.detail, self.sandbox.context):
            widget.configure(background=colors["field"], foreground=colors["fg"],
                             insertbackground=colors["fg"], selectbackground=colors["select"])
        for form in (self.tunables, self.events):
            form.canvas.configure(background=colors["bg"])

    def _build_header(self):
        head = ttk.LabelFrame(self.win, text="Moon-Bot")
        head.pack(fill="x", padx=6, pady=(6, 2))
        row = ttk.Frame(head)
        row.pack(fill="x", padx=4, pady=(4, 2))
        self.service_lbl = ttk.Label(row, text="● service : ?", foreground=STATUS_COLORS["idle"])
        self.service_lbl.pack(side="left")
        for action, confirm in START_ACTIONS:
            if action == "status":
                continue
            ttk.Button(row, text=action, width=8, command=lambda a=action, c=confirm: self._service(a, c)).pack(
                side="left", padx=2)
        ttk.Button(row, text="↻", width=3, command=self.refresh_all).pack(side="left", padx=(6, 2))
        ttk.Label(row, text="relevé toutes les").pack(side="left", padx=(8, 2))
        self.poll_var = tk.StringVar(value=str(self.poll_s))
        spin = ttk.Spinbox(row, from_=MIN_POLL_S, to=300, width=4, textvariable=self.poll_var,
                           command=self._poll_changed)
        spin.bind("<FocusOut>", lambda _e: self._poll_changed())
        spin.pack(side="left")
        ttk.Label(row, text="s").pack(side="left", padx=(2, 0))
        self.facts_lbl = ttk.Label(head, text="", foreground="#888")
        self.facts_lbl.pack(fill="x", padx=4)

        npc = ttk.Frame(head)
        npc.pack(fill="x", padx=4, pady=(2, 4))
        ttk.Label(npc, text="PNJ en jeu").pack(side="left")
        self.npc_var = tk.StringVar()
        self._npc_edited = False
        combo = ttk.Combobox(npc, textvariable=self.npc_var, values=[label for label, _ in NPC_CHOICES],
                             state="readonly", width=10)
        combo.pack(side="left", padx=4)
        combo.bind("<<ComboboxSelected>>", lambda _e: setattr(self, "_npc_edited", True))
        ttk.Label(npc, text="Note (dite en jeu, « | » coupe en répliques)").pack(side="left", padx=(6, 2))
        self.note_var = tk.StringVar()
        note = ttk.Entry(npc, textvariable=self.note_var)
        note.pack(side="left", fill="x", expand=True, padx=2)
        note.bind("<Key>", lambda _e: setattr(self, "_npc_edited", True))
        ttk.Button(npc, text="Appliquer", command=self._apply_npc).pack(side="left", padx=2)
        self.queue_lbl = ttk.Label(npc, text="file : ?")
        self.queue_lbl.pack(side="left", padx=(10, 2))
        ttk.Button(npc, text="Purger les erreurs", command=self._purge_errors).pack(side="left", padx=2)
        blank = ttk.Frame(head)
        blank.pack(fill="x", padx=4, pady=(0, 2))
        self.blank_var = tk.BooleanVar(value=False)
        self._blank_writing = False
        # Grisé tant que pc-serv n'a pas dit où il en est.
        self.blank_check = ttk.Checkbutton(blank, text="Mode blank", variable=self.blank_var,
                                           command=self._toggle_blank, state="disabled")
        self.blank_check.pack(side="left")
        self.blank_lbl = ttk.Label(blank, text="", foreground=STATUS_COLORS["idle"])
        self.blank_lbl.pack(side="left", padx=(8, 0))
        self.message_lbl = ttk.Label(head, text="", anchor="w")
        self.message_lbl.pack(fill="x", padx=4, pady=(0, 2))

    def _poll_changed(self):
        self.poll_s = self._read_poll(self.poll_var.get())

    def refresh_all(self):
        self.load_config()
        self._poll_status(force=True)
        self.lmstudio.refresh()

    # ---- service et statut -------------------------------------------------------
    def _service(self, action, confirm):
        self.ssh.run_chain([start_command(action, SERVICE, confirm)],
                           on_done=lambda _ok: (self.host.reveal(PAGE.key), self._poll_status(force=True)))

    def _poll_status(self, force=False):
        if self._poll_job is not None:
            self.win.after_cancel(self._poll_job)
            self._poll_job = None
        if not self._status_inflight:
            self._status_inflight = True
            self._ctl("status", self._apply_status, limit=RECENT_LIMIT)
        elif force:
            self._say("Relevé déjà en cours.")
        if self._shown:
            self._poll_job = self.win.after(self.poll_s * MS_PER_S, self._poll_status)

    def _apply_status(self, result):
        self._status_inflight = False
        if isinstance(result, Exception):
            self.service_lbl.config(text="● service : relevé impossible", foreground=STATUS_COLORS["idle"])
            self._say(f"pc-serv : {result}", "fail")
            return
        state = result.get("state")
        running = bool(result.get("pids"))
        if running and state and state["age_s"] > STATE_STALE_S:
            text, level = f"● figé ? état publié il y a {duration_label(state['age_s'])}", "warn"
        elif running:
            text, level = f"● en marche (pid {', '.join(map(str, result['pids']))})", "ok"
        else:
            text, level = "● arrêté", "fail"
        self.service_lbl.config(text=text, foreground=STATUS_COLORS[level])
        self._show_facts(state if running else None)
        self._show_blank(result.get("blank_mode"), state if running else None)
        npc = result.get("npc")
        # Un statut en cours de saisie n'est pas écrasé par le relevé.
        if npc and not self._npc_edited:
            self.npc_var.set(NPC_LABEL_BY_STATE.get(npc["online"], "?"))
            self.note_var.set(npc["note"])
        q = result.get("queue", {})
        self.queue_lbl.config(text=f"file : {q.get('pending', 0)} en attente · {q.get('processing', 0)} en cours"
                                   f" · {q.get('done', 0)} servies · {q.get('error', 0)} en erreur")
        if result.get("db_error"):
            self._say(f"base injoignable : {result['db_error']}", "fail")
        self._fill_conversations(result, state if running else None)

    def _show_facts(self, state):
        if not state:
            self.facts_lbl.config(text="aucun état publié (service arrêté, ou pas encore relancé avec "
                                       "le rechargement à chaud)")
            return
        model = state.get("model") or "?"
        if state.get("model_auto"):
            model += " (auto)"
        latency = state.get("latency_avg_s")
        parts = [f"modèle : {model}",
                 f"prompt : {state.get('prompt_source')} ({state.get('prompt_chars')} car.)",
                 f"notes : {state.get('figures_source')}",
                 f"en marche depuis {duration_label(time.time() - state.get('started_at', time.time()))}",
                 f"{state.get('replies', 0)} réponses", f"{state.get('errors', 0)} erreurs"]
        if latency is not None:
            parts.append(f"latence moyenne {latency:.1f} s")
        if state.get("last_error"):
            parts.append(f"dernière erreur il y a {duration_label(time.time() - state['last_error_at'])} : "
                         f"{state['last_error'][:120]}")
        self.facts_lbl.config(text="  ·  ".join(parts))

    def _show_blank(self, wanted, state):
        """`wanted` : ce que porte moonbot.env, ou None si pc-serv ne connaît pas
        ce réglage. `state` : ce que le service publie, ou None s'il est arrêté."""
        if self._blank_writing:
            return
        if wanted is None:
            self.blank_check.config(state="disabled")
            self.blank_lbl.config(text="pc-serv n'a pas encore ce réglage : git pull dans la page "
                                       "Serveur (SSH)", foreground=STATUS_COLORS["idle"])
            return
        self.blank_check.config(state="normal")
        self.blank_var.set(wanted)
        if state and "BLANK_MODE" not in state.get("tunables", {}):
            text, level = "sans effet tant que le service n'est pas relancé", "warn"
        elif wanted:
            text, level = ("actif : prompt maître et message du joueur seuls, sans fiche, données serveur "
                           "ni historique", "warn")
        else:
            text, level = "coupé : le bot reçoit tout son contexte", "idle"
        self.blank_lbl.config(text=text, foreground=STATUS_COLORS[level])

    def _toggle_blank(self):
        wanted = self.blank_var.get()
        self._blank_writing = True
        self.blank_check.config(state="disabled")

        def done(result):
            self._blank_writing = False
            self.blank_check.config(state="normal")
            if not self._after_write(result, "mode blank " + ("activé" if wanted else "coupé")
                                     + ", repris par le bot sous deux secondes"):
                self.blank_var.set(not wanted)

        tunable = ms.TUNABLE_BY_KEY["BLANK_MODE"]
        self._ctl("set-env", done, json.dumps({tunable.key: tunable.format(wanted)}))

    def _apply_npc(self):
        label = self.npc_var.get()
        state = dict(NPC_CHOICES).get(label)
        if state is None:
            self._say("Choisir un statut pour le PNJ.", "fail")
            return
        payload = json.dumps({"online": state, "note": self.note_var.get().strip()})

        def done(result):
            if self._after_write(result, f"PNJ passé « {label} » : il l'annonce à son prochain tour"):
                self._npc_edited = False

        self._ctl("set-status", done, payload)

    def _purge_errors(self):
        self._ctl("purge-errors", lambda r: self._after_write(
            r, f"{r.get('deleted', 0) if isinstance(r, dict) else 0} requêtes en erreur effacées"))

    def _after_write(self, result, success, reload_config=False):
        if isinstance(result, Exception):
            self._say(f"échec : {result}", "fail")
            return False
        self._say(success, "ok")
        if reload_config:
            self.load_config()
        self._poll_status(force=True)
        return True

    # ---- configuration ---------------------------------------------------------
    def load_config(self):
        self._ctl("config", self._apply_config)

    def _apply_config(self, result):
        if isinstance(result, Exception):
            self._say(f"configuration illisible : {result}", "fail")
            return
        self._config = result
        # Un prompt modifié et pas enregistré n'est pas écrasé par un relevé.
        edited = self.prompt_text.get("1.0", "end").strip()
        if edited == self._saved_prompt or not edited or self._force_prompt:
            self._set_prompt(result["prompt"], result["prompt_source"])
        else:
            self._say("Prompt modifié dans l'éditeur : gardé tel quel (« Recharger » reprend celui de "
                      "pc-serv).", "warn")
        self._force_prompt = False
        self._figures = dict(result["figures"])
        self._render_figures()
        self.figures_src_lbl.config(text=f"origine : {result['figures_source']}"
                                         + (f"  ·  fichier fautif : {result['figures_error']}"
                                            if result.get("figures_error") else ""))
        self.tunables.fill(result["values"])
        self.events.fill(result["values"])
        if result.get("env_errors"):
            self._say("moonbot.env : " + "; ".join(result["env_errors"]), "warn")

    # ---- prompt maître -------------------------------------------------------------
    def _build_prompt_tab(self):
        tab = ttk.Frame(self.tabs)
        self.tabs.add(tab, text="Prompt maître")
        bar = ttk.Frame(tab)
        bar.pack(fill="x", padx=6, pady=(6, 2))
        self.prompt_src_lbl = ttk.Label(bar, text="origine : ?")
        self.prompt_src_lbl.pack(side="left")
        ttk.Button(bar, text="Enregistrer (pris à chaud)", command=self._save_prompt).pack(side="right")
        ttk.Button(bar, text="Rétablir celui du code…", command=self._reset_prompt).pack(side="right", padx=4)
        ttk.Button(bar, text="Recharger", command=self._reload_prompt).pack(side="right")
        ttk.Button(bar, text="Exporter…", command=self._export_prompt).pack(side="right", padx=4)
        ttk.Button(bar, text="Importer…", command=self._import_prompt).pack(side="right")
        self.prompt_text = scrolledtext.ScrolledText(tab, wrap="word", undo=True, height=20)
        self.prompt_text.pack(fill="both", expand=True, padx=6, pady=2)
        self.prompt_text.bind("<<Modified>>", self._on_prompt_modified)
        self._bind_copy_menu(self.prompt_text)
        self.prompt_info_lbl = ttk.Label(tab, text="", anchor="w")
        self.prompt_info_lbl.pack(fill="x", padx=6, pady=(0, 4))
        self._saved_prompt = ""
        self._force_prompt = False

    def _reload_prompt(self):
        edited = self.prompt_text.get("1.0", "end").strip()
        if edited != self._saved_prompt and not messagebox.askyesno(
                "Recharger le prompt", "Les modifications non enregistrées seront perdues. Recharger ?",
                parent=self.win, icon="warning", default="no"):
            return
        self._force_prompt = True
        self.load_config()

    def _set_prompt(self, text, source):
        self._saved_prompt = text
        self.prompt_text.delete("1.0", "end")
        self.prompt_text.insert("1.0", text)
        self.prompt_text.edit_reset()
        self.prompt_text.edit_modified(False)
        origin = ("tools/" + source) if source != "code" else "le code de moonbot_service.py"
        self.prompt_src_lbl.config(text=f"origine : {origin}")
        self._update_prompt_info()

    def _on_prompt_modified(self, _event=None):
        if self.prompt_text.edit_modified():
            self.prompt_text.edit_modified(False)
            self._update_prompt_info()

    def _update_prompt_info(self):
        text = self.prompt_text.get("1.0", "end").strip()
        parts = [f"{len(text)} caractères", f"~{int(len(text) / CHARS_PER_TOKEN)} tokens"]
        missing = ms.missing_canaries(text)
        level = "idle"
        if missing:
            parts.append(f"canaris absents : {', '.join(missing)} — une fuite du prompt ne se verra plus")
            level = "warn"
        if text != self._saved_prompt:
            parts.append("modifié, pas enregistré")
            level = "warn" if level == "idle" else level
        if self._config and text == self._config["default_prompt"]:
            parts.append("identique au code")
        self.prompt_info_lbl.config(text="  ·  ".join(parts), foreground=STATUS_COLORS[level])

    def _save_prompt(self):
        text = self.prompt_text.get("1.0", "end").strip()
        if not text:
            self._say("Prompt vide : « Rétablir celui du code » plutôt.", "fail")
            return
        missing = ms.missing_canaries(text)
        if missing and not messagebox.askyesno(
                "Canaris absents", f"Le prompt n'a plus {', '.join(missing)}.\n\nCes marqueurs servent à "
                "repérer une réplique qui recrache le prompt. Enregistrer quand même ?",
                parent=self.win, icon="warning", default="no"):
            return

        def done(result):
            if self._after_write(result, f"prompt enregistré ({len(text)} caractères), repris par le bot "
                                         "sous deux secondes", reload_config=True):
                self._saved_prompt = text

        self._ctl("set-prompt", done, text)

    def _reset_prompt(self):
        if not messagebox.askyesno("Rétablir le prompt", "Effacer tools/moonbot_prompt.txt sur pc-serv ?\n\n"
                                   "Le bot reprend le prompt écrit dans son code. Le prompt édité est perdu "
                                   "(Exporter… le garde).", parent=self.win, icon="warning", default="no"):
            return
        self._ctl("reset-prompt", lambda r: self._after_write(r, "prompt du code rétabli", reload_config=True))

    def _export_prompt(self):
        path = filedialog.asksaveasfilename(parent=self.win, defaultextension=".txt", initialfile=ms.PROMPT_FILE,
                                            filetypes=(("Texte", "*.txt"),))
        if path:
            with open(path, "w", encoding="utf-8") as f:
                f.write(self.prompt_text.get("1.0", "end").strip() + "\n")

    def _import_prompt(self):
        path = filedialog.askopenfilename(parent=self.win, filetypes=(("Texte", "*.txt"), ("Tout", "*.*")))
        if not path:
            return
        with open(path, encoding="utf-8") as f:
            text = f.read().strip()
        self.prompt_text.delete("1.0", "end")
        self.prompt_text.insert("1.0", text)
        self._update_prompt_info()
        self._say("Prompt importé dans l'éditeur : pas encore enregistré.", "warn")

    # ---- notes d'identité ---------------------------------------------------------
    def _build_figures_tab(self):
        tab = ttk.Frame(self.tabs)
        self.tabs.add(tab, text="Notes d'identité")
        ttk.Label(tab, text="Quand une personne citée par le prompt écrit elle-même, le bot reçoit sa note : "
                            "il ne la renvoie pas vers elle-même. Le pseudo se compare sans casse ni symboles.",
                  foreground="#888", wraplength=780, justify="left").pack(anchor="w", padx=6, pady=(6, 2))
        self.figures_tree = ttk.Treeview(tab, columns=("pseudo", "note"), show="headings", height=10)
        self.figures_tree.heading("pseudo", text="Pseudo")
        self.figures_tree.heading("note", text="Note")
        self.figures_tree.column("pseudo", width=120, stretch=False)
        self.figures_tree.column("note", width=600)
        self.figures_tree.pack(fill="both", expand=True, padx=6, pady=2)
        self.figures_tree.bind("<<TreeviewSelect>>", self._on_figure_selected)
        edit = ttk.Frame(tab)
        edit.pack(fill="x", padx=6, pady=2)
        ttk.Label(edit, text="Pseudo").pack(side="left")
        self.figure_name_var = tk.StringVar()
        ttk.Entry(edit, textvariable=self.figure_name_var, width=16).pack(side="left", padx=4)
        ttk.Label(edit, text="Note").pack(side="left")
        self.figure_note_var = tk.StringVar()
        ttk.Entry(edit, textvariable=self.figure_note_var).pack(side="left", fill="x", expand=True, padx=4)
        ttk.Button(edit, text="Poser", command=self._put_figure).pack(side="left", padx=2)
        ttk.Button(edit, text="Retirer", command=self._remove_figure).pack(side="left", padx=2)
        bar = ttk.Frame(tab)
        bar.pack(fill="x", padx=6, pady=(2, 6))
        self.figures_src_lbl = ttk.Label(bar, text="origine : ?")
        self.figures_src_lbl.pack(side="left")
        ttk.Button(bar, text="Enregistrer (pris à chaud)", command=self._save_figures).pack(side="right")
        ttk.Button(bar, text="Rétablir celles du code…", command=self._reset_figures).pack(side="right", padx=4)

    def _render_figures(self):
        self.figures_tree.delete(*self.figures_tree.get_children())
        for name in sorted(self._figures):
            self.figures_tree.insert("", "end", iid=name, values=(name, self._figures[name]))

    def _on_figure_selected(self, _event=None):
        selection = self.figures_tree.selection()
        if selection:
            self.figure_name_var.set(selection[0])
            self.figure_note_var.set(self._figures.get(selection[0], ""))

    def _put_figure(self):
        name = ms.normalize_name(self.figure_name_var.get())
        note = self.figure_note_var.get().strip()
        if not name or not note:
            self._say("Pseudo et note sont requis.", "fail")
            return
        self._figures[name] = note
        self._render_figures()
        self._say(f"note de « {name} » posée : pas encore enregistrée.", "warn")

    def _remove_figure(self):
        name = ms.normalize_name(self.figure_name_var.get())
        if self._figures.pop(name, None) is not None:
            self._render_figures()
            self._say(f"note de « {name} » retirée : pas encore enregistré.", "warn")

    def _save_figures(self):
        payload = json.dumps(self._figures, ensure_ascii=False)
        self._ctl("set-figures", lambda r: self._after_write(
            r, f"{len(self._figures)} notes enregistrées", reload_config=True), payload)

    def _reset_figures(self):
        if messagebox.askyesno("Rétablir les notes", "Effacer tools/moonbot_figures.json sur pc-serv ?\n\n"
                               "Le bot reprend les notes écrites dans son code.", parent=self.win,
                               icon="warning", default="no"):
            self._ctl("reset-figures", lambda r: self._after_write(r, "notes du code rétablies",
                                                                   reload_config=True))

    # ---- réglages -------------------------------------------------------------------
    def _build_tunables_tabs(self):
        self.tunables = TunablesForm(
            self.tabs, ms.FORM_TUNABLES, ms.GROUPS,
            lambda changes: self._save_tunables(changes, "repris par le bot sous deux secondes"), self._say)
        self.tabs.add(self.tunables.frame, text="Réglages")
        self.events = TunablesForm(
            self.tabs, ms.NPC_TUNABLES, ms.NPC_GROUPS,
            lambda changes: self._save_tunables(changes, "repris par le PNJ en vingt secondes, ou à son retour "
                                                         "s'il est parti"), self._say)
        self.tabs.add(self.events.frame, text="Événements")

    def _save_tunables(self, changes, taken):
        self._ctl("set-env", lambda r: self._after_write(
            r, f"moonbot.env réécrit ({', '.join(sorted(changes))}), {taken}",
            reload_config=True), json.dumps(changes))

    # ---- conversations ------------------------------------------------------------
    def _build_conversations_tab(self):
        tab = ttk.Frame(self.tabs)
        self.tabs.add(tab, text="Conversations")
        bar = ttk.Frame(tab)
        bar.pack(fill="x", padx=6, pady=(6, 2))
        ttk.Label(bar, text="Joueur").pack(side="left")
        self.conv_filter_var = tk.StringVar()
        self.conv_filter_var.trace_add("write", lambda *_: self._render_recent())
        ttk.Entry(bar, textvariable=self.conv_filter_var, width=18).pack(side="left", padx=4)
        self.conv_errors_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(bar, text="erreurs seules", variable=self.conv_errors_var,
                        command=self._render_recent).pack(side="left")
        ttk.Button(bar, text="Vider toute la mémoire…", command=self._forget_all).pack(side="right")
        ttk.Button(bar, text="Oublier ce joueur", command=self._forget_selected).pack(side="right", padx=4)

        panes = ttk.PanedWindow(tab, orient="horizontal")
        panes.pack(fill="both", expand=True, padx=6, pady=2)
        left = ttk.Frame(panes)
        panes.add(left, weight=3)
        columns = ("heure", "joueur", "statut", "message", "reponse")
        self.recent_tree = ttk.Treeview(left, columns=columns, show="headings", height=12)
        for col, title, width in (("heure", "Heure", 70), ("joueur", "Joueur", 100), ("statut", "Statut", 70),
                                  ("message", "Message", 220), ("reponse", "Réponse", 300)):
            self.recent_tree.heading(col, text=title)
            self.recent_tree.column(col, width=width, stretch=col in ("message", "reponse"))
        self.recent_tree.tag_configure("error", foreground=STATUS_COLORS["fail"])
        self.recent_tree.tag_configure("waiting", foreground=STATUS_COLORS["warn"])
        self.recent_tree.pack(fill="both", expand=True)
        self.recent_tree.bind("<<TreeviewSelect>>", self._on_recent_selected)
        self.detail = scrolledtext.ScrolledText(left, height=7, wrap="word", state="disabled")
        self.detail.pack(fill="x", pady=(4, 0))
        self._bind_copy_menu(self.detail)

        right = ttk.Frame(panes)
        panes.add(right, weight=1)
        ttk.Label(right, text="En mémoire du bot").pack(anchor="w")
        self.memory_tree = ttk.Treeview(right, columns=("joueur", "messages"), show="headings", height=8)
        self.memory_tree.heading("joueur", text="Joueur")
        self.memory_tree.heading("messages", text="Messages")
        self.memory_tree.column("messages", width=70, stretch=False)
        self.memory_tree.pack(fill="both", expand=True)
        ttk.Label(right, text="Habitués (chatbot_memory)").pack(anchor="w", pady=(6, 0))
        self.regulars_tree = ttk.Treeview(right, columns=("joueur", "n", "vu"), show="headings", height=8)
        for col, title, width in (("joueur", "Joueur", 100), ("n", "Échanges", 70), ("vu", "Dernière fois", 120)):
            self.regulars_tree.heading(col, text=title)
            self.regulars_tree.column(col, width=width)
        self.regulars_tree.pack(fill="both", expand=True)
        self._recent = []

    def _fill_conversations(self, result, state):
        self._recent = result.get("recent", [])
        self._render_recent()
        self.memory_tree.delete(*self.memory_tree.get_children())
        for player, count in sorted((state or {}).get("conversations", {}).items(), key=lambda i: -i[1]):
            self.memory_tree.insert("", "end", values=(player, count))
        self.regulars_tree.delete(*self.regulars_tree.get_children())
        for row in result.get("regulars", []):
            self.regulars_tree.insert("", "end", values=(row.get("player"), row.get("message_count"),
                                                        str(row.get("last_seen", ""))[:16]))

    def _render_recent(self):
        wanted = ms.normalize_name(self.conv_filter_var.get())
        selection = self.recent_tree.selection()
        self.recent_tree.delete(*self.recent_tree.get_children())
        for row in self._recent:
            if wanted and wanted not in ms.normalize_name(row["player"]):
                continue
            if self.conv_errors_var.get() and row["status"] != "error":
                continue
            tag = {"error": "error", "pending": "waiting", "processing": "waiting"}.get(row["status"], "")
            self.recent_tree.insert("", "end", iid=str(row["id"]), tags=(tag,), values=(
                str(row["created_at"])[11:19], row["player"], row["status"],
                row["message"], row["response"].replace("|", " ⏎ ")))
        for iid in selection:
            if self.recent_tree.exists(iid):
                self.recent_tree.selection_set(iid)

    def _on_recent_selected(self, _event=None):
        selection = self.recent_tree.selection()
        row = next((r for r in self._recent if str(r["id"]) == (selection[0] if selection else None)), None)
        self.detail.config(state="normal")
        self.detail.delete("1.0", "end")
        if row:
            self.detail.insert("end", f"{row['created_at']}  {row['player']}  [{row['status']}]\n"
                                      f"Contexte : {row['context']}\n\n{row['message']}\n\n"
                                      f"→ {row['response'].replace('|', chr(10) + '→ ')}")
        self.detail.config(state="disabled")

    def _selected_player(self):
        for tree in (self.recent_tree, self.memory_tree, self.regulars_tree):
            selection = tree.selection()
            if selection:
                return str(tree.item(selection[0], "values")[1 if tree is self.recent_tree else 0])
        return ""

    def _forget_selected(self):
        player = self._selected_player() or self.conv_filter_var.get().strip()
        if not player:
            self._say("Choisir un joueur (sélection ou champ Joueur).", "fail")
            return
        self._ctl("forget", lambda r: self._after_write(r, f"« {player} » oublié : sa prochaine phrase "
                                                           "repart de zéro"), player)

    def _forget_all(self):
        if messagebox.askyesno("Vider la mémoire", "Le bot oublie toutes les conversations en cours ?\n\n"
                               "Les habitués (chatbot_memory) restent.", parent=self.win, icon="warning",
                               default="no"):
            self._ctl("forget", lambda r: self._after_write(r, "mémoire du bot vidée"), ms.FORGET_ALL)

    # ---- journal du bot -------------------------------------------------------------
    def _build_log_tab(self):
        tab = ttk.Frame(self.tabs)
        self.tabs.add(tab, text="Journal du bot")
        bar = ttk.Frame(tab)
        bar.pack(fill="x", padx=6, pady=(6, 2))
        ttk.Label(bar, text=f"pc-serv : log/{SERVICE}.console.log").pack(side="left")
        ttk.Checkbutton(bar, text="suivre à l'ouverture", variable=self.autolog_var).pack(side="left", padx=8)
        self.log_btn = ttk.Button(bar, text="Suivre", command=self._toggle_log)
        self.log_btn.pack(side="right")
        self.log_console = StreamConsole(tab, self._bind_copy_menu, height=20)
        self.log_console.frame.pack(fill="both", expand=True, padx=6, pady=(2, 6))
        self._log_events = queue.Queue()
        self._log_runner = ProcessRunner(self._log_events)

    def _toggle_log(self):
        if self._log_runner.busy:
            self._log_runner.stop()
            return
        shell = f"tail -n {LOG_TAIL_LINES} -F log/{SERVICE}.console.log"
        try:
            self._log_runner.start(self.ssh.ssh_argv(shell), None)
        except OSError as exc:
            self.log_console.append(f"ssh impossible : {exc}", "fail")
            return
        self.log_btn.config(text="Arrêter")
        self.log_console.append(f"── {shell}", "cmd")

    def _drain_log(self):
        try:
            while True:
                kind, payload = self._log_events.get_nowait()
                if kind == "exit":
                    self.log_console.append(f"── suivi interrompu (code {payload})", "info")
                    self.log_btn.config(text="Suivre")
                    continue
                line = clean_line(payload)
                lowered = line.lower()
                if "erreur" in lowered or "traceback" in lowered or "error" in lowered:
                    tag = "fail"
                elif "rechargé" in lowered or "oubli" in lowered or "vidée" in lowered:
                    tag = "ok"
                elif "->" in line:
                    tag = "output"
                elif "[moonbot]" in lowered:
                    tag = "input"
                else:
                    tag = "out"
                self.log_console.append(line, tag)
        except queue.Empty:
            pass
