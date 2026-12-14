"""Sous-onglets « LM Studio » et « Bac à sable » de la page Moonbot.

LM Studio tourne sur CE poste (le bot, sur pc-serv, l'appelle par le réseau) :
tout passe ici par la commande `lms` locale, sans ssh.

  - LM Studio : état du serveur, modèles chargés et présents sur le disque,
    chargement avec ses options (contexte, GPU, parallélisme, TTL),
    déchargement, et le flux `lms log stream` en direct, filtrable.
  - Bac à sable : une question posée au modèle avec le prompt de l'éditeur,
    même pas enregistré, et les réglages du formulaire. Réponse BRUTE : le
    service y ajoute ses filtres (radotage, fuite du prompt, coupe des
    phrases), que ce bac ne rejoue pas.
"""
import json
import os
import queue
import re
import shutil
import subprocess
import threading
import time
import tkinter as tk
import urllib.error
import urllib.request
from collections import deque
from tkinter import filedialog, messagebox, scrolledtext, ttk

from log_panel import clean_line
from tables_panel import NO_WINDOW, ProcessRunner

DRAIN_MS = 120
LMS_TIMEOUT_S = 30
CONSOLE_BUFFER = 20000
SEARCH_DEBOUNCE_MS = 250
CONSOLE_BG = "#111"
CONSOLE_FG = "#ccc"
CONSOLE_COLORS = {"out": "#ccc", "err": "#e88", "cmd": "#6af", "ok": "#5c5", "fail": "#f55",
                  "input": "#8cf", "output": "#fc8", "stats": "#9d9", "info": "#888"}
LMS_HOME_BIN = os.path.join(os.path.expanduser("~"), ".lmstudio", "bin")
LOG_SOURCES = ("model", "server", "runtime")
LOG_FILTERS = ("entrées et sorties", "input", "output")
GPU_CHOICES = ("auto", "max", "off", "0.5", "0.75")
DEFAULT_CHAT_URL = "http://127.0.0.1:1234/v1/chat/completions"
SANDBOX_TIMEOUT_S = 180
BYTES_PER_GIB = 1024 ** 3
MS_PER_S = 1000


def find_lms():
    """La commande lms : dans le PATH, sinon là où LM Studio l'installe."""
    found = shutil.which("lms")
    if found:
        return found
    for name in ("lms.exe", "lms"):
        candidate = os.path.join(LMS_HOME_BIN, name)
        if os.path.isfile(candidate):
            return candidate
    return None


def size_label(size_bytes):
    return f"{size_bytes / BYTES_PER_GIB:.1f} Gio" if size_bytes else ""


class StreamConsole:
    """Une console sombre qui garde ses lignes : la recherche et la pause
    s'appliquent aussi à ce qui est déjà affiché."""

    def __init__(self, parent, bind_copy_menu, height=14):
        self.frame = ttk.Frame(parent)
        bar = ttk.Frame(self.frame)
        bar.pack(fill="x", pady=(0, 2))
        ttk.Label(bar, text="Recherche").pack(side="left")
        self.search_var = tk.StringVar()
        self.search_var.trace_add("write", lambda *_: self._schedule_render())
        ttk.Entry(bar, textvariable=self.search_var, width=24).pack(side="left", padx=4)
        self.regex_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(bar, text="regex", variable=self.regex_var,
                        command=self._schedule_render).pack(side="left")
        self.only_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(bar, text="correspondances seules", variable=self.only_var,
                        command=self._schedule_render).pack(side="left", padx=4)
        self.pause_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(bar, text="pause", variable=self.pause_var,
                        command=self._on_pause).pack(side="left", padx=4)
        ttk.Button(bar, text="Enregistrer…", command=self._save).pack(side="right")
        ttk.Button(bar, text="Effacer", command=self.clear).pack(side="right", padx=4)
        self.held_lbl = ttk.Label(bar, text="", foreground="#888")
        self.held_lbl.pack(side="right", padx=4)
        self.text = scrolledtext.ScrolledText(self.frame, height=height, state="disabled", wrap="word",
                                              background=CONSOLE_BG, foreground=CONSOLE_FG,
                                              insertbackground=CONSOLE_FG)
        self.text.pack(fill="both", expand=True)
        for tag, color in CONSOLE_COLORS.items():
            self.text.tag_config(tag, foreground=color)
        self.text.tag_config("match", background="#554400")
        bind_copy_menu(self.text)
        self._lines = deque(maxlen=CONSOLE_BUFFER)
        self._held = 0
        self._job = None
        self._pattern = None

    def append(self, line, tag="out"):
        stamped = (time.strftime("%H:%M:%S"), line, tag)
        self._lines.append(stamped)
        if self.pause_var.get():
            self._held += 1
            self.held_lbl.config(text=f"{self._held} en attente")
            return
        if self._visible(line):
            self._insert(stamped, scroll=True)

    def clear(self):
        self._lines.clear()
        self._held = 0
        self.held_lbl.config(text="")
        self.text.config(state="normal")
        self.text.delete("1.0", "end")
        self.text.config(state="disabled")

    def _compile(self):
        query = self.search_var.get()
        if not query:
            self._pattern = None
            return
        try:
            self._pattern = re.compile(query if self.regex_var.get() else re.escape(query), re.IGNORECASE)
        except re.error:
            self._pattern = None

    def _visible(self, line):
        return not (self.only_var.get() and self._pattern is not None and not self._pattern.search(line))

    def _insert(self, stamped, scroll):
        stamp, line, tag = stamped
        widget = self.text
        at_end = widget.yview()[1] >= 1.0
        widget.config(state="normal")
        start = widget.index("end-1c")
        widget.insert("end", f"{stamp}  {line}\n", tag)
        if self._pattern is not None:
            for match in self._pattern.finditer(line):
                offset = len(stamp) + 2
                widget.tag_add("match", f"{start}+{offset + match.start()}c", f"{start}+{offset + match.end()}c")
        widget.config(state="disabled")
        if scroll and at_end:
            widget.see("end")

    def _schedule_render(self):
        if self._job is not None:
            self.text.after_cancel(self._job)
        self._job = self.text.after(SEARCH_DEBOUNCE_MS, self._render)

    def _render(self):
        self._job = None
        self._compile()
        self.text.config(state="normal")
        self.text.delete("1.0", "end")
        self.text.config(state="disabled")
        for stamped in self._lines:
            if self._visible(stamped[1]):
                self._insert(stamped, scroll=False)
        self.text.see("end")

    def _on_pause(self):
        if not self.pause_var.get():
            self._held = 0
            self.held_lbl.config(text="")
            self._render()

    def _save(self):
        path = filedialog.asksaveasfilename(parent=self.text, defaultextension=".log",
                                            filetypes=(("Journal", "*.log"), ("Texte", "*.txt")))
        if not path:
            return
        with open(path, "w", encoding="utf-8") as f:
            for stamp, line, _tag in self._lines:
                f.write(f"{stamp}  {line}\n")


class _Worker:
    """Lance des fonctions bloquantes hors du fil de Tk ; le rappel revient
    dans le fil de Tk."""

    def __init__(self, widget):
        self._widget = widget
        self._results = queue.Queue()
        widget.after(DRAIN_MS, self._drain)

    def run(self, work, on_result):
        def target():
            try:
                result = work()
            except Exception as exc:  # noqa: BLE001 - l'erreur se montre dans l'onglet
                result = exc
            self._results.put((on_result, result))

        threading.Thread(target=target, daemon=True).start()

    def _drain(self):
        try:
            while True:
                on_result, result = self._results.get_nowait()
                on_result(result)
        except queue.Empty:
            pass
        self._widget.after(DRAIN_MS, self._drain)


def _run_lms(lms, args):
    done = subprocess.run([lms, *args], capture_output=True, stdin=subprocess.DEVNULL,
                          timeout=LMS_TIMEOUT_S, creationflags=NO_WINDOW)
    out = done.stdout.decode("utf-8", "replace")
    if done.returncode != 0:
        raise RuntimeError((done.stderr.decode("utf-8", "replace") or out).strip() or f"code {done.returncode}")
    return out


class LmStudioTab:
    def __init__(self, parent, settings, section, bind_copy_menu):
        self.frame = ttk.Frame(parent)
        self._lms = find_lms()
        self._worker = _Worker(self.frame)
        get = lambda key, default="": settings.get(section, key, default)  # noqa: E731
        self.source_var = tk.StringVar(value=get("lms_source", "model"))
        self.filter_var = tk.StringVar(value=get("lms_filter", LOG_FILTERS[0]))
        self.stats_var = tk.BooleanVar(value=settings.get_bool(section, "lms_stats", True))
        self.autostream_var = tk.BooleanVar(value=settings.get_bool(section, "lms_autostream", False))
        self.load_ctx_var = tk.StringVar(value=get("load_context", ""))
        self.load_gpu_var = tk.StringVar(value=get("load_gpu", "max"))
        self.load_parallel_var = tk.StringVar(value=get("load_parallel", ""))
        self.load_ttl_var = tk.StringVar(value=get("load_ttl", ""))
        self.load_model_var = tk.StringVar(value=get("load_model", ""))
        self._stream_events = queue.Queue()
        self._stream = ProcessRunner(self._stream_events)
        self._action_events = queue.Queue()
        self._action = ProcessRunner(self._action_events)
        self._pending_load = None  # arguments du « lms load » à lancer après le déchargement
        self._build(bind_copy_menu)
        self.frame.after(DRAIN_MS, self._drain)

    def settings_data(self):
        return {"lms_source": self.source_var.get(), "lms_filter": self.filter_var.get(),
                "lms_stats": self.stats_var.get(), "lms_autostream": self.autostream_var.get(),
                "load_context": self.load_ctx_var.get().strip(), "load_gpu": self.load_gpu_var.get().strip(),
                "load_parallel": self.load_parallel_var.get().strip(), "load_ttl": self.load_ttl_var.get().strip(),
                "load_model": self.load_model_var.get().strip()}

    # ---- construction -------------------------------------------------------
    def _build(self, bind_copy_menu):
        top = ttk.Frame(self.frame)
        top.pack(fill="x", padx=6, pady=(6, 2))
        self.server_lbl = ttk.Label(top, text="serveur : ?")
        self.server_lbl.pack(side="left")
        ttk.Button(top, text="↻", width=3, command=self.refresh).pack(side="left", padx=4)
        ttk.Button(top, text="Démarrer le serveur", command=lambda: self._lms_action(
            ["server", "start"], "lms server start")).pack(side="left", padx=2)
        ttk.Button(top, text="Arrêter le serveur…", command=self._stop_server).pack(side="left", padx=2)
        ttk.Label(top, text=self._lms or "lms introuvable (PATH, ~/.lmstudio/bin)",
                  foreground="#888").pack(side="right")

        models = ttk.LabelFrame(self.frame, text="Modèles chargés")
        models.pack(fill="x", padx=6, pady=4)
        columns = ("ident", "taille", "contexte", "parallele", "etat", "ttl")
        self.loaded = ttk.Treeview(models, columns=columns, show="headings", height=3)
        for col, title, width in (("ident", "Identifiant", 260), ("taille", "Taille", 80),
                                  ("contexte", "Contexte", 90), ("parallele", "Parallèle", 70),
                                  ("etat", "État", 80), ("ttl", "TTL", 70)):
            self.loaded.heading(col, text=title)
            self.loaded.column(col, width=width, stretch=col == "ident")
        self.loaded.pack(fill="x", padx=4, pady=(4, 2))
        row = ttk.Frame(models)
        row.pack(fill="x", padx=4, pady=(0, 4))
        ttk.Button(row, text="Décharger la sélection", command=self._unload_selected).pack(side="left")
        ttk.Button(row, text="Tout décharger…", command=self._unload_all).pack(side="left", padx=4)

        load = ttk.LabelFrame(self.frame, text="Charger un modèle")
        load.pack(fill="x", padx=6, pady=4)
        self.model_box = ttk.Combobox(load, textvariable=self.load_model_var, width=44)
        self.model_box.grid(row=0, column=0, columnspan=4, padx=4, pady=4, sticky="ew")
        ttk.Button(load, text="Charger", command=lambda: self._load(estimate=False)).grid(row=0, column=4, padx=2)
        ttk.Button(load, text="Estimer la mémoire", command=lambda: self._load(estimate=True)).grid(
            row=0, column=5, padx=2)
        fields = (("Contexte (tokens)", self.load_ctx_var, None), ("GPU", self.load_gpu_var, GPU_CHOICES),
                  ("Parallèle", self.load_parallel_var, None), ("TTL (s)", self.load_ttl_var, None))
        for index, (label, var, choices) in enumerate(fields):
            cell = ttk.Frame(load)
            cell.grid(row=1, column=index, padx=4, pady=(0, 4), sticky="w")
            ttk.Label(cell, text=label).pack(side="left")
            widget = (ttk.Combobox(cell, textvariable=var, values=choices, width=7) if choices
                      else ttk.Entry(cell, textvariable=var, width=8))
            widget.pack(side="left", padx=(4, 0))
        ttk.Label(load, text="Vide : la valeur de LM Studio. Charger décharge d'abord tout autre modèle : "
                             "le bot suit celui qui est chargé.", foreground="#888").grid(
            row=2, column=0, columnspan=6, padx=4, pady=(0, 4), sticky="w")
        load.columnconfigure(3, weight=1)

        stream = ttk.LabelFrame(self.frame, text="Flux LM Studio  (lms log stream)")
        stream.pack(fill="both", expand=True, padx=6, pady=(4, 6))
        opts = ttk.Frame(stream)
        opts.pack(fill="x", padx=4, pady=(4, 2))
        ttk.Label(opts, text="Source").pack(side="left")
        ttk.Combobox(opts, textvariable=self.source_var, values=LOG_SOURCES, state="readonly",
                     width=8).pack(side="left", padx=4)
        ttk.Label(opts, text="Filtre").pack(side="left")
        ttk.Combobox(opts, textvariable=self.filter_var, values=LOG_FILTERS, state="readonly",
                     width=16).pack(side="left", padx=4)
        ttk.Checkbutton(opts, text="statistiques (--stats)", variable=self.stats_var).pack(side="left", padx=4)
        ttk.Checkbutton(opts, text="démarrer à l'ouverture", variable=self.autostream_var).pack(side="left")
        self.stream_btn = ttk.Button(opts, text="Démarrer le flux", command=self.toggle_stream)
        self.stream_btn.pack(side="right")
        self.stream_lbl = ttk.Label(opts, text="", foreground="#888")
        self.stream_lbl.pack(side="right", padx=6)
        self.console = StreamConsole(stream, bind_copy_menu)
        self.console.frame.pack(fill="both", expand=True, padx=4, pady=(2, 4))

    # ---- relevé ---------------------------------------------------------------
    def on_shown(self):
        self.refresh()
        if self.autostream_var.get() and not self._stream.busy:
            self.toggle_stream()

    def refresh(self):
        if not self._lms:
            self.server_lbl.config(text="lms introuvable : LM Studio n'est pas installé sur ce poste")
            return
        lms = self._lms

        def work():
            server = _run_lms(lms, ["server", "status"]).strip()
            loaded = json.loads(_run_lms(lms, ["ps", "--json"]) or "[]")
            available = json.loads(_run_lms(lms, ["ls", "--json"]) or "[]")
            return server, loaded, available

        self._worker.run(work, self._apply)

    def _apply(self, result):
        if isinstance(result, Exception):
            self.server_lbl.config(text=f"lms : {result}")
            return
        server, loaded, available = result
        self.server_lbl.config(text=f"serveur : {server.splitlines()[-1] if server else '?'}")
        self.loaded.delete(*self.loaded.get_children())
        for model in loaded:
            ttl_ms = model.get("ttlMs")
            self.loaded.insert("", "end", iid=model.get("identifier") or model.get("modelKey"), values=(
                model.get("identifier") or model.get("modelKey", ""), size_label(model.get("sizeBytes")),
                model.get("contextLength", ""), model.get("parallel", ""), model.get("status", ""),
                f"{ttl_ms // MS_PER_S} s" if ttl_ms else ""))
        keys = [m.get("modelKey") for m in available if m.get("type") in ("llm", "vlm") and m.get("modelKey")]
        self.model_box.config(values=keys)

    # ---- actions --------------------------------------------------------------
    def _lms_action(self, args, label):
        if not self._lms:
            return
        if self._action.busy:
            self.console.append("Une commande lms tourne déjà.", "fail")
            return
        self.console.append(f"── {label}", "cmd")
        try:
            self._action.start([self._lms, *args], None)
        except OSError as exc:
            self.console.append(f"lms impossible : {exc}", "fail")

    def _stop_server(self):
        if messagebox.askyesno("Arrêter LM Studio", "Arrêter le serveur LM Studio ?\n\nSting-Bot ne pourra plus "
                               "répondre tant qu'il n'est pas relancé.", parent=self.frame, icon="warning",
                               default="no"):
            self._lms_action(["server", "stop"], "lms server stop")

    def _unload_selected(self):
        selection = self.loaded.selection()
        if selection:
            self._lms_action(["unload", selection[0]], f"lms unload {selection[0]}")

    def _unload_all(self):
        if messagebox.askyesno("Tout décharger", "Décharger tous les modèles ?\n\nSting-Bot restera muet "
                               "jusqu'au prochain chargement.", parent=self.frame, icon="warning", default="no"):
            self._lms_action(["unload", "--all"], "lms unload --all")

    def _load(self, estimate):
        model = self.load_model_var.get().strip()
        if not model:
            self.console.append("Choisir un modèle à charger.", "fail")
            return
        args = ["load", model, "-y"]
        options = (("--context-length", self.load_ctx_var), ("--parallel", self.load_parallel_var),
                   ("--ttl", self.load_ttl_var))
        for flag, var in options:
            value = var.get().strip()
            if value:
                if not value.isdigit():
                    self.console.append(f"{flag} : un entier est attendu, pas « {value} ».", "fail")
                    return
                args += [flag, value]
        gpu = self.load_gpu_var.get().strip()
        if gpu and gpu != "auto":
            args += ["--gpu", gpu]
        if estimate:
            self._lms_action(args + ["--estimate-only"], " ".join(["lms", *args, "--estimate-only"]))
            return
        # Le bot prend le premier modèle chargé : on n'en laisse qu'un.
        if self._action.busy:
            self.console.append("Une commande lms tourne déjà.", "fail")
            return
        self._pending_load = args
        self._lms_action(["unload", "--all"], "lms unload --all (avant chargement)")

    # ---- flux -------------------------------------------------------------------
    def toggle_stream(self):
        if self._stream.busy:
            self._stream.stop()
            return
        if not self._lms:
            self.console.append("lms introuvable : pas de flux.", "fail")
            return
        args = ["log", "stream", "--source", self.source_var.get()]
        chosen = self.filter_var.get()
        if self.source_var.get() == "model" and chosen in ("input", "output"):
            args += ["--filter", chosen]
        if self.stats_var.get():
            args.append("--stats")
        self.console.append("── lms " + " ".join(args), "cmd")
        try:
            self._stream.start([self._lms, *args], None)
        except OSError as exc:
            self.console.append(f"lms impossible : {exc}", "fail")
            return
        self.stream_btn.config(text="Arrêter le flux")
        self.stream_lbl.config(text="● en direct")

    def stop(self):
        self._stream.stop()
        self._action.stop()

    def _drain(self):
        try:
            while True:
                kind, payload = self._stream_events.get_nowait()
                if kind == "exit":
                    self.console.append(f"── flux arrêté (code {payload})", "info")
                    self.stream_btn.config(text="Démarrer le flux")
                    self.stream_lbl.config(text="")
                    continue
                line = clean_line(payload)
                if line.strip():
                    self.console.append(line, _stream_tag(line, kind))
        except queue.Empty:
            pass
        try:
            while True:
                kind, payload = self._action_events.get_nowait()
                if kind == "exit":
                    self.console.append(f"── terminé (code {payload})", "ok" if payload == 0 else "fail")
                    # Le déchargement qui précède un chargement peut échouer
                    # faute de modèle chargé : le chargement part quand même.
                    pending, self._pending_load = self._pending_load, None
                    if pending:
                        self._lms_action(pending, "lms " + " ".join(pending))
                    else:
                        self.refresh()
                    continue
                line = clean_line(payload)
                if line.strip():
                    self.console.append(line, "err" if kind == "err" else "out")
        except queue.Empty:
            pass
        self.frame.after(DRAIN_MS, self._drain)


def _stream_tag(line, kind):
    lowered = line.lower()
    if kind == "err" or "error" in lowered:
        return "fail"
    if "input" in lowered[:40]:
        return "input"
    if "output" in lowered[:40]:
        return "output"
    if "tok/s" in lowered or "tokens" in lowered[:60]:
        return "stats"
    return "out"


class SandboxTab:
    """Une question au modèle, hors du jeu, avec le prompt de l'éditeur."""

    def __init__(self, parent, settings, section, bind_copy_menu, get_prompt, get_tunables):
        self.frame = ttk.Frame(parent)
        self._get_prompt = get_prompt      # () -> texte de l'éditeur de prompt
        self._get_tunables = get_tunables  # () -> {clé: valeur} du formulaire, ou None s'il est fautif
        self._worker = _Worker(self.frame)
        self._history = []                 # tours précédents, si « garder la conversation »
        self._busy = False
        self.url_var = tk.StringVar(value=settings.get(section, "sandbox_url", DEFAULT_CHAT_URL))
        self.player_var = tk.StringVar(value=settings.get(section, "sandbox_player", "Testeur"))
        self.keep_var = tk.BooleanVar(value=settings.get_bool(section, "sandbox_keep", True))
        self._build(bind_copy_menu)

    def settings_data(self):
        return {"sandbox_url": self.url_var.get().strip(), "sandbox_player": self.player_var.get().strip(),
                "sandbox_keep": self.keep_var.get()}

    def _build(self, bind_copy_menu):
        head = ttk.Frame(self.frame)
        head.pack(fill="x", padx=6, pady=(6, 2))
        ttk.Label(head, text="URL").pack(side="left")
        ttk.Entry(head, textvariable=self.url_var, width=44).pack(side="left", padx=4)
        ttk.Label(head, text="Joueur").pack(side="left", padx=(8, 0))
        ttk.Entry(head, textvariable=self.player_var, width=16).pack(side="left", padx=4)
        ttk.Checkbutton(head, text="garder la conversation", variable=self.keep_var).pack(side="left", padx=4)
        ttk.Button(head, text="Nouvelle conversation", command=self._reset).pack(side="right")

        ttk.Label(self.frame, text="Contexte ajouté au message, comme le service le compose (facultatif) : "
                                   "[JOUEUR] …, [DONNÉES SERVEUR] …", foreground="#888").pack(
            anchor="w", padx=6)
        self.context = tk.Text(self.frame, height=3, wrap="word")
        self.context.pack(fill="x", padx=6, pady=(0, 4))
        ask = ttk.Frame(self.frame)
        ask.pack(fill="x", padx=6, pady=2)
        ttk.Label(ask, text="Message").pack(side="left")
        self.message_var = tk.StringVar()
        entry = ttk.Entry(ask, textvariable=self.message_var)
        entry.pack(side="left", fill="x", expand=True, padx=4)
        entry.bind("<Return>", lambda _e: self._send())
        self.send_btn = ttk.Button(ask, text="Envoyer", command=self._send)
        self.send_btn.pack(side="left")
        ttk.Label(self.frame, text="Prompt de l'éditeur (même non enregistré) et réglages du formulaire. "
                                   "Réponse BRUTE du modèle : les filtres du service ne s'y appliquent pas.",
                  foreground="#888").pack(anchor="w", padx=6)
        self.output = scrolledtext.ScrolledText(self.frame, height=14, state="disabled", wrap="word",
                                                background=CONSOLE_BG, foreground=CONSOLE_FG)
        self.output.pack(fill="both", expand=True, padx=6, pady=(2, 6))
        for tag, color in CONSOLE_COLORS.items():
            self.output.tag_config(tag, foreground=color)
        bind_copy_menu(self.output)

    def _write(self, text, tag="out"):
        self.output.config(state="normal")
        self.output.insert("end", text + "\n", tag)
        self.output.config(state="disabled")
        self.output.see("end")

    def _reset(self):
        self._history = []
        self.output.config(state="normal")
        self.output.delete("1.0", "end")
        self.output.config(state="disabled")

    def _send(self):
        message = self.message_var.get().strip()
        if not message or self._busy:
            return
        tunables = self._get_tunables()
        if tunables is None:
            self._write("Réglages fautifs dans l'onglet Réglages : corriger avant d'essayer.", "fail")
            return
        context = self.context.get("1.0", "end").strip()
        content = f"{context}\n{message}" if context else message
        player = self.player_var.get().strip() or "Testeur"
        history = self._history if self.keep_var.get() else []
        messages = ([{"role": "system", "content": self._get_prompt()}] + history
                    + [{"role": "user", "content": content}])
        body = {"messages": messages, "max_tokens": tunables["LLM_MAX_TOKENS"],
                "temperature": tunables["LLM_TEMPERATURE"], "top_p": tunables["LLM_TOP_P"],
                "top_k": tunables["LLM_TOP_K"], "min_p": tunables["LLM_MIN_P"],
                "repeat_penalty": tunables["LLM_REPEAT_PENALTY"],
                "presence_penalty": tunables["LLM_PRESENCE_PENALTY"],
                "frequency_penalty": tunables["LLM_FREQUENCY_PENALTY"]}
        if tunables["LLM_MODEL"] and tunables["LLM_MODEL"].lower() != "auto":
            body["model"] = tunables["LLM_MODEL"]
        if tunables["LLM_REASONING"]:
            body["reasoning_effort"] = tunables["LLM_REASONING"]
        url = self.url_var.get().strip() or DEFAULT_CHAT_URL
        self._write(f"{player} › {message}", "input")
        self._busy = True
        self.send_btn.config(state="disabled")
        self.message_var.set("")

        def work():
            started = time.monotonic()
            request = urllib.request.Request(url, data=json.dumps(body).encode("utf-8"),
                                             headers={"Content-Type": "application/json"}, method="POST")
            try:
                with urllib.request.urlopen(request, timeout=SANDBOX_TIMEOUT_S) as response:
                    data = json.loads(response.read().decode("utf-8"))
            except urllib.error.HTTPError as exc:
                raise RuntimeError(f"HTTP {exc.code} — {exc.read().decode('utf-8', 'replace')[:400]}") from exc
            return data, time.monotonic() - started

        def done(result):
            self._busy = False
            self.send_btn.config(state="normal")
            if isinstance(result, Exception):
                self._write(f"échec : {result}", "fail")
                return
            data, elapsed = result
            choice = data["choices"][0]
            reply = (choice["message"].get("content") or "").strip()
            reasoning = choice["message"].get("reasoning_content") or choice["message"].get("reasoning") or ""
            usage = data.get("usage", {})
            self._write(f"Sting-Bot › {reply or '(réponse vide)'}", "output")
            details = [f"{elapsed:.1f} s", f"fin : {choice.get('finish_reason')}",
                       f"{usage.get('prompt_tokens', '?')} tokens de prompt",
                       f"{usage.get('completion_tokens', '?')} tokens de réponse", f"{len(reply)} caractères",
                       f"modèle : {data.get('model', '?')}"]
            if reasoning:
                details.append(f"raisonnement : {len(reasoning)} caractères")
            self._write("   " + "  ·  ".join(details), "info")
            if self.keep_var.get():
                self._history += [{"role": "user", "content": content}, {"role": "assistant", "content": reply}]

        self._worker.run(work, done)
