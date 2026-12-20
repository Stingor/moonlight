"""Panneau « Postes » de MoonlightAdmin.

Les postes de bâtisse de moonclient sont des worktrees fixes, chacun avec un
dossier de bâtisse déjà chaud, que les sessions Claude prennent au lieu de
bâtir à neuf (`.claude/skills/batir-et-tester/postes.py`). Une prise ne
recompile que ce qui a changé depuis la dernière bâtisse du poste : un poste
tenu à jour à la main épargne ce temps aux sessions.

Le panneau lit `postes.py etat --json` toutes les quelques secondes et montre,
pour chaque poste, s'il est libre ou pris (par quel chantier, depuis quand),
sa révision, et combien de commits de main ont suivi sa dernière chauffe.
« Chauffer » lance `postes.py chauffer` sur les postes choisis : remis sur
main, puis rebâtis. Un poste pris par une session n'est jamais touché :
postes.py le saute.

« Garder chauds » chauffe d'office, quand aucune chauffe ne tourne, les postes
libres dont le retard atteint le seuil. Une chauffe prend toute la machine : la
case est décochée par défaut.

Le dépôt et le Python sont ceux du panneau Tables. Le reste se retient dans la
section [postes] de MoonlightAdmin.ini.
"""
import json
import os
import queue
import subprocess
import threading
import time
import tkinter as tk
from tkinter import messagebox, scrolledtext, ttk

from tables_panel import CONSOLE_COLORS, DRAIN_MS, NO_WINDOW, ProcessRunner
from tabs_host import PageSpec

SETTINGS_SECTION = "postes"
PAGE = PageSpec("postes", "Postes", "Moonlight - Postes de bâtisse", 820, 480)
POSTES_SCRIPT = os.path.join(".claude", "skills", "batir-et-tester", "postes.py")
STATUS_TIMEOUT_S = 60
REFRESH_SHOWN_MS = 5000      # relevé quand la page est visible
REFRESH_HIDDEN_MS = 60000    # relevé caché : seulement pour « Garder chauds »
DEFAULT_AUTO_THRESHOLD = 5   # commits de main depuis la dernière chauffe
MAX_AUTO_THRESHOLD = 500
# Pour montrer l'avancée d'une chauffe : la dernière ligne de son journal, lue
# dans ses derniers octets seulement.
LOG_TAIL_BYTES = 4096
SECONDS_PER_MINUTE = 60
SECONDS_PER_HOUR = 3600
SECONDS_PER_DAY = 86400
WARM_BY = "chauffe"

COLUMNS = (
    # clé, titre, largeur
    ("poste", "Poste", 60),
    ("etat", "État", 260),
    ("rev", "Révision", 240),
    ("chauffe", "Dernière chauffe", 260),
)
ROW_COLORS = {"ok": "#3a3", "stale": "#c80", "busy": "#48c", "warm": "#a5f", "bad": "#d44"}


def format_age(seconds):
    seconds = max(0, int(seconds))
    if seconds < SECONDS_PER_HOUR:
        return f"{seconds // SECONDS_PER_MINUTE} min"
    if seconds < SECONDS_PER_DAY:
        hours, rest = divmod(seconds, SECONDS_PER_HOUR)
        return f"{hours} h {rest // SECONDS_PER_MINUTE:02d}"
    return f"{seconds // SECONDS_PER_DAY} j"


def stale_commits(record):
    """Les commits de main qu'une prise du poste recompilerait, au plus.

    Depuis la dernière chauffe si elle est connue ; sinon depuis la révision du
    poste, faute de mieux."""
    warm = record.get("chauffe")
    if warm and warm.get("retard") is not None:
        return warm["retard"]
    return record.get("retard")


def failed_warm(record):
    """Vrai si la dernière chauffe du poste a échoué : son exe peut dater d'avant."""
    return bool((record.get("chauffe") or {}).get("echec"))


def tail_line(path):
    try:
        with open(path, "rb") as handle:
            handle.seek(0, os.SEEK_END)
            handle.seek(max(0, handle.tell() - LOG_TAIL_BYTES))
            lines = handle.read().decode("utf-8", "replace").splitlines()
    except OSError:
        return ""
    return next((line.strip() for line in reversed(lines) if line.strip()), "")


def describe(record, now):
    """(texte de l'état, étiquette de couleur) d'un poste."""
    if not record.get("present"):
        return "absent : « Chauffer » le crée", "bad"
    lock = record.get("verrou")
    if lock:
        since = format_age(now - float(lock.get("pris_le") or now))
        if lock.get("par") == WARM_BY:
            if lock.get("abandonne"):
                return "chauffe interrompue : se reprendra d'office", "bad"
            progress = tail_line(record.get("journal", ""))
            return f"en chauffe depuis {since}  {progress}", "warm"
        text = f"pris : « {lock.get('chantier')} » depuis {since}"
        if lock.get("abandonne"):
            return text + "  ⚠ abandonné", "bad"
        return text, "busy"
    if failed_warm(record):
        return "dernière chauffe ratée : double-clic pour son journal", "bad"
    if not record.get("chaud"):
        return "froid : jamais bâti", "bad"
    stale = stale_commits(record)
    if stale == 0:
        return "libre, à jour", "ok"
    return f"libre, {stale if stale is not None else '?'} commit(s) à rattraper", "stale"


class PostesWindow:
    """Page « Postes » (tabs_host.py), construite à sa première apparition."""

    def __init__(self, root, host, settings, bind_copy_menu, path_vars):
        self.root = root
        self.host = host
        self.paths = path_vars  # StringVar partagées avec le panneau Tables
        self.events = queue.Queue()
        self.runner = ProcessRunner(self.events)
        self._bind_copy_menu = bind_copy_menu
        self.auto = tk.BooleanVar(value=settings.get_bool(SETTINGS_SECTION, "auto", False))
        self.ninja = tk.BooleanVar(value=settings.get_bool(SETTINGS_SECTION, "ninja", False))
        try:
            threshold = int(settings.get(SETTINGS_SECTION, "seuil", DEFAULT_AUTO_THRESHOLD))
        except ValueError:
            threshold = DEFAULT_AUTO_THRESHOLD
        self.threshold = tk.IntVar(value=max(1, min(threshold, MAX_AUTO_THRESHOLD)))
        self.records = []
        self._fetching = False
        self._shown = False
        self._auto_run = False   # la chauffe en cours vient de « Garder chauds »
        self._run_label = "Chauffe"  # ce que fait le processus en cours, pour son bilan
        self.win = None
        # Drainés et relevés même page jamais montrée : « Garder chauds » en dépend.
        self.root.after(DRAIN_MS, self._drain)
        self.root.after(REFRESH_HIDDEN_MS, self._tick)

    # ---- réglages -----------------------------------------------------------
    def settings_data(self):
        try:
            threshold = self.threshold.get()
        except tk.TclError:
            threshold = DEFAULT_AUTO_THRESHOLD
        return {"auto": self.auto.get(), "ninja": self.ninja.get(), "seuil": threshold}

    def busy(self):
        return self.runner.busy

    # ---- page ---------------------------------------------------------------
    def show(self):
        self.host.reveal(PAGE.key)

    def on_page_shown(self):
        if self.win is None:
            self._build()
        self._shown = True
        self._refresh()

    def on_page_hidden(self):
        self._shown = False

    def _build(self):
        self.win = self.host.body(PAGE.key)
        body = ttk.Frame(self.win)
        body.pack(fill="both", expand=True)

        listing = ttk.Frame(body)
        listing.pack(fill="x", padx=8, pady=(8, 4))
        self.tree = ttk.Treeview(listing, columns=[c[0] for c in COLUMNS], show="headings",
                                 height=5, selectmode="extended")
        for key, title, width in COLUMNS:
            self.tree.heading(key, text=title)
            self.tree.column(key, width=width, stretch=key == "etat", anchor="w")
        for tag, color in ROW_COLORS.items():
            self.tree.tag_configure(tag, foreground=color)
        self.tree.pack(fill="x")
        self.tree.bind("<Double-Button-1>", lambda e: self._open_log())
        self.summary_lbl = ttk.Label(body, text="", foreground="#888")
        self.summary_lbl.pack(anchor="w", padx=12)

        actions = ttk.Frame(body)
        actions.pack(fill="x", padx=8, pady=4)
        self.warm_stale_btn = ttk.Button(actions, text="▶ Chauffer les postes en retard",
                                         command=self._warm_stale)
        self.warm_stale_btn.pack(side="left", padx=(0, 4))
        self.warm_sel_btn = ttk.Button(actions, text="Chauffer la sélection",
                                       command=self._warm_selection)
        self.warm_sel_btn.pack(side="left", padx=4)
        self.stop_btn = ttk.Button(actions, text="■ Arrêter", state="disabled",
                                   command=self.runner.stop)
        self.stop_btn.pack(side="left", padx=4)
        self.unlock_btn = ttk.Button(actions, text="Déverrouiller", command=self._unlock_selection)
        self.unlock_btn.pack(side="left", padx=4)
        ttk.Checkbutton(actions, text="refaire pour Ninja (--ninja)",
                        variable=self.ninja).pack(side="left", padx=8)
        ttk.Button(actions, text="Rafraîchir", command=self._refresh).pack(side="right", padx=4)
        ttk.Button(actions, text="Journal du poste", command=self._open_log).pack(side="right", padx=4)

        auto = ttk.Frame(body)
        auto.pack(fill="x", padx=8, pady=(0, 4))
        ttk.Checkbutton(auto, text="Garder chauds : chauffer d'office un poste libre dès",
                        variable=self.auto, command=self._refresh).pack(side="left")
        ttk.Spinbox(auto, from_=1, to=MAX_AUTO_THRESHOLD, width=5,
                    textvariable=self.threshold).pack(side="left", padx=4)
        ttk.Label(auto, text="commit(s) de retard (prend toute la machine le temps de bâtir)").pack(
            side="left")

        out = ttk.LabelFrame(body, text="Sortie")
        out.pack(fill="both", expand=True, padx=8, pady=(4, 8))
        self.console = scrolledtext.ScrolledText(out, height=10, state="disabled", wrap="none",
                                                 background="#111", foreground="#ccc",
                                                 insertbackground="#ccc", font=("Consolas", 9))
        self.console.pack(fill="both", expand=True, padx=4, pady=4)
        for tag, color in CONSOLE_COLORS.items():
            self.console.tag_config(tag, foreground=color)
        self._bind_copy_menu(self.console)
        self._set_running(self.runner.busy)

    # ---- relevé -------------------------------------------------------------
    def _script(self):
        repo = self.paths["repo"].get().strip()
        return repo, os.path.join(repo, POSTES_SCRIPT)

    def _python(self):
        return self.paths["python"].get().strip() or "python"

    def _tick(self):
        """Relevé périodique : vif quand la page se voit, lent sinon, et seulement
        si « Garder chauds » a besoin de savoir."""
        if self._shown or self.auto.get():
            self._refresh()
        self.root.after(REFRESH_SHOWN_MS if self._shown else REFRESH_HIDDEN_MS, self._tick)

    def _refresh(self):
        if self._fetching:
            return
        repo, script = self._script()
        if not os.path.isfile(script):
            self.events.put(("status", f"postes.py introuvable : {script} (dépôt du panneau Tables)"))
            return
        self._fetching = True
        argv = [self._python(), script, "etat", "--json"]

        def fetch():
            try:
                done = subprocess.run(argv, cwd=repo, capture_output=True, timeout=STATUS_TIMEOUT_S,
                                      creationflags=NO_WINDOW,
                                      env=dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1"))
                if done.returncode != 0:
                    raise ValueError(done.stderr.decode("utf-8", "replace").strip())
                self.events.put(("records", json.loads(done.stdout.decode("utf-8"))))
            except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
                self.events.put(("status", f"État des postes illisible : {exc}"))
            finally:
                self.events.put(("fetched", None))

        threading.Thread(target=fetch, daemon=True).start()

    def _show_records(self, records):
        self.records = records
        if self.win is not None:
            now = time.time()
            selected = set(self.tree.selection())
            self.tree.delete(*self.tree.get_children())
            for record in records:
                text, tag = describe(record, now)
                rev = record.get("head", "")
                if record.get("retard"):
                    rev += f"  ({record['retard']} derrière main)"
                warm = record.get("chauffe")
                if warm:
                    stale = warm.get("retard")
                    age = format_age(now - float(warm.get('le') or now))
                    if warm.get("echec"):
                        warm_text = f"ratée il y a {age}"
                    else:
                        warm_text = (f"il y a {age}, "
                                     f"{'?' if stale is None else stale} commit(s) depuis")
                else:
                    warm_text = "inconnue"
                iid = str(record["poste"])
                self.tree.insert("", "end", iid=iid, tags=(tag,),
                                 values=(f"poste-{record['poste']}", text, rev, warm_text))
                if iid in selected:
                    self.tree.selection_add(iid)
            free = [r for r in records if r.get("present") and not r.get("verrou") and r.get("chaud")]
            ready = [r for r in free if stale_commits(r) == 0 and not failed_warm(r)]
            self.summary_lbl.configure(
                text=f"{len(free)} libre(s), dont {len(ready)} à jour ; "
                     f"{sum(1 for r in records if r.get('verrou'))} pris.  "
                     "Double-clic : journal de la dernière chauffe.")
        self._auto_warm()

    def _auto_warm(self):
        if not self.auto.get() or self.runner.busy:
            return
        try:
            threshold = self.threshold.get()
        except tk.TclError:
            return
        due = [r["poste"] for r in self.records
               if r.get("present") and not r.get("verrou")
               and (not r.get("chaud") or (stale_commits(r) or 0) >= threshold)]
        if due:
            self._warm(due, "Garder chauds")
            self._auto_run = self.runner.busy

    # ---- chauffe ------------------------------------------------------------
    def _warm_stale(self):
        due = [r["poste"] for r in self.records
               if not r.get("verrou") and (not r.get("present") or not r.get("chaud")
                                           or failed_warm(r) or stale_commits(r) != 0)]
        if not due:
            self._write("Aucun poste libre en retard.", "ok")
            return
        self._warm(due, "Chauffe")

    def _unlock_selection(self):
        """Rend le poste choisi : son travail est sauvegardé, il revient sur main, libre.

        Un verrou dont le preneur vit encore se rend sur confirmation seulement : une
        session Claude qui y bâtit perdrait son arbre sous ses pieds."""
        if self.runner.busy:
            return
        chosen = self.tree.selection()
        record = next((r for r in self.records if str(r["poste"]) in chosen), None)
        if record is None:
            self._write("Choisir d'abord un poste dans la liste.", "fail")
            return
        lock = record.get("verrou")
        if not lock:
            self._write(f"poste-{record['poste']} n'est pas verrouillé.", "ok")
            return
        if not lock.get("abandonne") and not messagebox.askyesno(
                "Déverrouiller",
                f"poste-{record['poste']} est tenu par « {lock.get('chantier')} », dont le "
                "processus vit encore.\n\nSon travail sera sauvegardé dans .postes/rendus/, "
                "puis le poste remis sur main. Une session qui y travaille encore perdra "
                "son arbre.\n\nDéverrouiller quand même ?",
                icon="warning", parent=self.win):
            return
        repo, script = self._script()
        argv = [self._python(), script, "rendre", "--poste", str(record["poste"]), "--force"]
        self._run(argv, repo, "Déverrouillage", f"poste-{record['poste']}")

    def _warm_selection(self):
        chosen = sorted(int(iid) for iid in self.tree.selection())
        if not chosen:
            self._write("Choisir d'abord un ou plusieurs postes dans la liste.", "fail")
            return
        self._warm(chosen, "Chauffe")

    def _warm(self, numbers, label):
        if self.runner.busy:
            return
        repo, script = self._script()
        argv = [self._python(), script, "chauffer", "--poste", *map(str, numbers)]
        if self.ninja.get():
            argv.append("--ninja")
        self._run(argv, repo, label, f"poste(s) {', '.join(map(str, numbers))}")

    def _run(self, argv, repo, label, target):
        self._write(f"{label} : {target}  —  {' '.join(argv)}", "cmd")
        try:
            self.runner.start(argv, repo)
        except OSError as exc:
            self._write(f"Lancement impossible : {exc}", "fail")
            return
        self._run_label = label
        self._set_running(True)
        self._refresh()

    def _set_running(self, running):
        if self.win is None:
            return
        self.stop_btn.configure(state="normal" if running else "disabled")
        for button in (self.warm_stale_btn, self.warm_sel_btn, self.unlock_btn):
            button.configure(state="disabled" if running else "normal")

    def _open_log(self):
        chosen = self.tree.selection()
        record = next((r for r in self.records if str(r["poste"]) in chosen), None)
        path = record.get("journal") if record else None
        if not path or not os.path.isfile(path):
            self._write("Aucun journal de chauffe pour ce poste.", "fail")
            return
        os.startfile(path)

    # ---- sortie -------------------------------------------------------------
    def _write(self, text, tag="out"):
        if self.win is None:
            return
        at_bottom = self.console.yview()[1] >= 0.999
        self.console.configure(state="normal")
        self.console.insert("end", time.strftime("%H:%M:%S  ") + text + "\n", tag)
        self.console.configure(state="disabled")
        if at_bottom:
            self.console.see("end")

    def _drain(self):
        try:
            while True:
                try:
                    kind, payload = self.events.get_nowait()
                except queue.Empty:
                    break
                if kind == "records":
                    self._show_records(payload)
                elif kind == "fetched":
                    self._fetching = False
                elif kind == "status":
                    self._write(payload, "fail")
                elif kind == "exit":
                    self._write(f"{self._run_label} terminé(e) (code {payload}).",
                                "ok" if payload == 0 else "fail")
                    self._set_running(False)
                    if self._auto_run and payload != 0:
                        # Relancer d'office une chauffe qui échoue la referait en boucle.
                        self.auto.set(False)
                        self._write("« Garder chauds » décoché : la chauffe a échoué.", "fail")
                    self._auto_run = False
                    self._refresh()
                else:
                    self._write(payload, kind)
        finally:
            self.root.after(DRAIN_MS, self._drain)
