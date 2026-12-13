"""Section repliable des panneaux de MoonlightAdmin.

La tête est une étiquette cliquable au-dessus d'un cadre, et non le titre d'un
LabelFrame : un LabelFrame vidé se réduit à son trait et rogne son titre.
Repliée, la tête porte un résumé, pour qu'on lise l'essentiel sans ouvrir.
"""
from tkinter import ttk

ARROW_OPEN = "▾"
ARROW_CLOSED = "▸"
SUMMARY_SEPARATOR = "  ·  "


class CollapsibleSection:
    """`body` reçoit le contenu ; `summary` est appelé à chaque repli et à
    chaque `refresh_header()`, et rend le texte montré tête repliée."""

    def __init__(self, parent, title, summary=None, is_open=False, pady=4):
        self._title = title
        self._summary = summary
        self._is_open = is_open
        self.box = ttk.Frame(parent)
        self.box.pack(fill="x", padx=8, pady=pady)
        self.header = ttk.Label(self.box, cursor="hand2")
        self.header.pack(anchor="w")
        self.header.bind("<Button-1>", lambda _e: self.toggle())
        self.body = ttk.Frame(self.box, relief="groove", borderwidth=2, padding=2)
        self._show()

    def toggle(self):
        self._is_open = not self._is_open
        self._show()

    def refresh_header(self):
        arrow = ARROW_OPEN if self._is_open else ARROW_CLOSED
        summary = "" if self._is_open or self._summary is None else self._summary()
        self.header.config(text=f"{arrow} {self._title}" + (SUMMARY_SEPARATOR + summary if summary else ""))

    def _show(self):
        self.refresh_header()
        if self._is_open:
            self.body.pack(fill="x")
        else:
            self.body.pack_forget()
