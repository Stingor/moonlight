"""Les réglages de Moon-Bot (moonbot_service.py) que l'on retouche à chaud.

Partagé par trois programmes, qui doivent lire la même chose :

  - le service, qui prend ses valeurs ici et les relit quand moonbot.env change ;
  - moonbot_ctl.py, sur pc-serv, qui lit et réécrit moonbot.env pour l'onglet ;
  - l'onglet « Moonbot » de MoonlightAdmin, qui en construit son formulaire.

Rien ici ne touche au réseau, à la base ni à Tk : ce module s'essaie seul
(moonbot_settings_test.py).

Un réglage absent de moonbot.env prend sa valeur par défaut. Une valeur
illisible aussi : un réglage mal tapé ne doit pas arrêter le bot.
Les secrets (base, Discord, clé d'API) ne sont pas des réglages : ils restent
dans moonbot.env, que l'onglet ne montre pas, et se prennent au redémarrage.
"""
import json
from dataclasses import dataclass

ENV_FILE = "moonbot.env"
# À côté de moonbot.env, dans tools/ ; absents, le service prend ce que porte
# son code.
PROMPT_FILE = "moonbot_prompt.txt"
FIGURES_FILE = "moonbot_figures.json"
# Déposé par moonbot_ctl.py, consommé puis effacé par le service : un pseudo
# par ligne, ou FORGET_ALL, dont il oublie l'historique de conversation.
FORGET_FILE = "moonbot_forget.txt"
FORGET_ALL = "*"
# Écrit par le service toutes les quelques secondes : modèle, compteurs,
# conversations en mémoire. Sa date dit s'il vit encore.
STATE_FILE = "moonbot_state.json"

# Marqueurs semés dans le prompt maître : les retrouver dans une réplique
# prouve qu'il a fuité. Un prompt qui les perd ne se surveille plus.
PROMPT_CANARIES = ("SBK7F3A", "SBK2E9B", "SBK5D1C")

COMMENT_PREFIX = "#"
ASSIGN = "="

KIND_FLOAT = "float"
KIND_INT = "int"
KIND_TEXT = "text"
KIND_CHOICE = "choice"
KIND_SWITCH = "switch"
SWITCH_TEXT = {"1": True, "0": False}


@dataclass(frozen=True)
class Tunable:
    key: str          # nom dans moonbot.env ET nom de la globale du service
    kind: str         # KIND_*
    default: object
    group: str
    label: str
    help: str
    minimum: float = None
    maximum: float = None
    choices: tuple = ()
    npc_var: str = ""     # NPC_TUNABLES : la variable de moonbot.npc qu'il règle
    npc_scale: int = 1    # et ce qui convertit l'unité du formulaire en la sienne

    def npc_value(self, value):
        """`value` dans l'unité du PNJ, dont les variables sont entières."""
        return round(value * self.npc_scale)

    def parse(self, raw):
        """La valeur que porte `raw` (texte de moonbot.env), ou ValueError."""
        text = raw.strip()
        if self.kind == KIND_TEXT:
            return text
        if self.kind == KIND_CHOICE:
            if text not in self.choices:
                raise ValueError(f"« {text} » n'est pas parmi {', '.join(map(repr, self.choices))}")
            return text
        if self.kind == KIND_SWITCH:
            if text not in SWITCH_TEXT:
                raise ValueError(f"« {text} » : 1 (oui) ou 0 (non)")
            return SWITCH_TEXT[text]
        value = int(text) if self.kind == KIND_INT else float(text)
        if self.minimum is not None and value < self.minimum:
            raise ValueError(f"{value} sous le minimum {self.minimum}")
        if self.maximum is not None and value > self.maximum:
            raise ValueError(f"{value} au-dessus du maximum {self.maximum}")
        return value

    def format(self, value):
        """Le texte qu'on écrit dans moonbot.env pour `value`."""
        if self.kind == KIND_SWITCH:
            return "1" if value else "0"
        return str(value)


GROUP_LLM = "Serveur LLM"
GROUP_SAMPLING = "Échantillonnage"
GROUP_LENGTH = "Longueur et raisonnement"
GROUP_ECHO = "Anti-radotage"
GROUP_MEMORY = "Mémoire et cadence"
GROUP_CONTEXT = "Contexte"
GROUPS = (GROUP_LLM, GROUP_SAMPLING, GROUP_LENGTH, GROUP_ECHO, GROUP_MEMORY, GROUP_CONTEXT)

REASONING_CHOICES = ("", "none", "low", "medium", "high")

TUNABLES = (
    Tunable("LLM_URL", KIND_TEXT, "http://localhost:1234/v1/chat/completions", GROUP_LLM,
            "URL de chat", "Point d'entrée OpenAI du serveur LLM (LM Studio : port 1234, Ollama : 11434)."),
    Tunable("LLM_MODEL", KIND_TEXT, "", GROUP_LLM,
            "Modèle", "Vide ou « auto » : le modèle chargé dans LM Studio. Un nom le fige."),
    Tunable("LLM_MODEL_TTL", KIND_FLOAT, 60.0, GROUP_LLM,
            "Fraîcheur du modèle (s)", "En mode auto, délai avant de redemander quel modèle est chargé.",
            1, 3600),
    Tunable("LLM_TIMEOUT", KIND_FLOAT, 60.0, GROUP_LLM,
            "Délai de réponse (s)", "Au-delà, la requête échoue. Un modèle froid est lent au premier appel.",
            5, 600),
    Tunable("LLM_TEMPERATURE", KIND_FLOAT, 0.85, GROUP_SAMPLING,
            "Température", "Plus haut : plus inventif, plus décousu.", 0, 2),
    Tunable("LLM_TOP_P", KIND_FLOAT, 0.9, GROUP_SAMPLING,
            "top_p", "Masse de probabilité gardée à chaque mot.", 0, 1),
    Tunable("LLM_TOP_K", KIND_INT, 40, GROUP_SAMPLING,
            "top_k", "Nombre de candidats gardés à chaque mot (0 : sans limite).", 0, 500),
    Tunable("LLM_MIN_P", KIND_FLOAT, 0.05, GROUP_SAMPLING,
            "min_p", "Écarte les mots moins probables que cette fraction du meilleur.", 0, 1),
    Tunable("LLM_REPEAT_PENALTY", KIND_FLOAT, 1.05, GROUP_SAMPLING,
            "repeat_penalty", "Pénalité llama.cpp des mots récents. Au-delà de 1.3, la sortie se dégrade.",
            0.5, 2),
    Tunable("LLM_PRESENCE_PENALTY", KIND_FLOAT, 0.0, GROUP_SAMPLING,
            "presence_penalty", "Laisser à 0 : Qwen le lie au mélange de langues.", -2, 2),
    Tunable("LLM_FREQUENCY_PENALTY", KIND_FLOAT, 0.6, GROUP_SAMPLING,
            "frequency_penalty", "Casse les doublons (0.6 : -44 % de répliques dupliquées au banc).", -2, 2),
    Tunable("LLM_MAX_TOKENS", KIND_INT, 180, GROUP_LENGTH,
            "max_tokens", "Plafond de la réplique. Le bot vise ~60 tokens.", 16, 4096),
    Tunable("LLM_MAX_SENTENCES", KIND_INT, 0, GROUP_LENGTH,
            "Phrases au plus", "Coupe la réplique après N phrases (0 : pas de coupe).", 0, 20),
    Tunable("LLM_REASONING", KIND_CHOICE, "", GROUP_LENGTH,
            "reasoning_effort", "Modèles à raisonnement : « none » coupe le monologue interne. "
            "Vide : paramètre non transmis.", choices=REASONING_CHOICES),
    Tunable("ECHO_RATIO", KIND_FLOAT, 0.42, GROUP_ECHO,
            "Seuil de ressemblance", "Une réplique trop proche d'une récente est retirée. "
            "Plus bas : plus de seconds tirages.", 0, 1),
    Tunable("ECHO_MEMORY", KIND_INT, 12, GROUP_ECHO,
            "Répliques comparées", "Combien de répliques récentes, tous joueurs confondus.", 1, 500),
    Tunable("VARIETY_RECALL", KIND_INT, 3, GROUP_ECHO,
            "Amorces rappelées", "Débuts de répliques récentes que le modèle a consigne d'éviter.", 0, 20),
    Tunable("ECHO_OPENING", KIND_INT, 6, GROUP_ECHO,
            "Mots de l'amorce", "Longueur du début de réplique comparé.", 1, 20),
    Tunable("HISTORY_MAX", KIND_INT, 20, GROUP_MEMORY,
            "Historique commun", "Messages que le bot relit avant de répondre, tous joueurs confondus "
            "(questions et réponses).", 0, 200),
    Tunable("CLEANUP_HOURS", KIND_INT, 1, GROUP_MEMORY,
            "Rétention de la file (h)", "Les requêtes plus vieilles s'effacent de chatbot_queue.", 1, 720),
    Tunable("DISCORD_POLL_SEC", KIND_FLOAT, 2.0, GROUP_MEMORY,
            "Relève Discord (s)", "Intervalle de lecture du salon, quand la connexion directe est coupée.", 0.5, 60),
    Tunable("BLANK_MODE", KIND_SWITCH, False, GROUP_CONTEXT,
            "Mode blank", "Le modèle ne reçoit que le prompt maître et le message du joueur."),
)

GROUP_EVT_CHAT = "Conversation et présence"
GROUP_EVT_LOWHP = "Moquerie sur un joueur à peu de PV"
GROUP_EVT_TRIP = "Départ en donjon"
GROUP_EVT_PVP = "Défi PvP"
GROUP_EVT_MVP = "Chasse au MVP"
GROUP_EVT_GRUDGE = "Reproche au tueur d'un MVP"
NPC_GROUPS = (GROUP_EVT_CHAT, GROUP_EVT_LOWHP, GROUP_EVT_TRIP, GROUP_EVT_PVP, GROUP_EVT_MVP, GROUP_EVT_GRUDGE)

MINUTE_S = 60
MINUTE_MS = 60_000
PERMILLE = 10            # un pourcentage à une décimale, tiré sur 1000
DAY_MIN = 1440
DRAW_HELP = ("Tirage toutes les 3 s, une fois le délai passé : à 1 %, l'attente moyenne est de 5 min. "
             "0 : jamais.")

# Les réglages du PNJ. Le service les dépose dans NPC_TABLE, que moonbot.npc
# relit ; leurs défauts sont aussi dans son OnInit (moonbot_settings_test.py
# vérifie qu'ils concordent).
NPC_TABLE = "chatbot_settings"
NPC_TUNABLES = (
    Tunable("EVT_CHAT_COOLDOWN_S", KIND_INT, 5, GROUP_EVT_CHAT,
            "Délai entre deux appels (s)", "Un joueur qui nomme le bot avant la fin du délai est ignoré.",
            0, 600, npc_var=".chat_cooldown"),
    Tunable("EVT_LISTEN_S", KIND_INT, 30, GROUP_EVT_CHAT,
            "Écoute après une réplique (s)", "Le joueur à qui il vient de parler lui répond sans le nommer. "
            "0 : jamais.", 0, 600, npc_var=".ecoute_duree"),
    Tunable("EVT_RANGE", KIND_INT, 6, GROUP_EVT_CHAT,
            "Rayon de détection (cases)", "Joueurs à peu de PV, et premier voisin écouté après une annonce.",
            1, 14, npc_var=".scanr"),
    Tunable("EVT_WANDER_S", KIND_INT, 60, GROUP_EVT_CHAT,
            "Balade toutes les (s)", "0 : il reste assis.", 0, 3600, npc_var=".balade"),
    Tunable("EVT_WANDER_RADIUS", KIND_INT, 5, GROUP_EVT_CHAT,
            "Rayon de balade (cases)", "Autour de sa place à Gonryun.", 1, 15, npc_var=".wr"),
    Tunable("EVT_IDLE_MIN", KIND_INT, 15, GROUP_EVT_CHAT,
            "Mise en veille (min)", "Sans joueur actif depuis ce temps, il s'endort : ni événement ni balade.",
            1, DAY_MIN, npc_var=".veille_idle", npc_scale=MINUTE_S),
    Tunable("EVT_LOWHP_PCT", KIND_INT, 5, GROUP_EVT_LOWHP,
            "Seuil de PV (%)", "Il se moque d'un joueur proche à ce pourcentage ou moins. 0 : jamais.",
            0, 100, npc_var=".lowhp_pct"),
    Tunable("EVT_LOWHP_COOLDOWN_MIN", KIND_INT, 15, GROUP_EVT_LOWHP,
            "Délai entre deux moqueries (min)", "Tous joueurs confondus.",
            1, DAY_MIN, npc_var=".lowhp_cooldown", npc_scale=MINUTE_S),
    Tunable("EVT_TRIP_CHANCE", KIND_FLOAT, 1.5, GROUP_EVT_TRIP,
            "Chance de départ (%)", DRAW_HELP, 0, 100, npc_var=".trip_chance", npc_scale=PERMILLE),
    Tunable("EVT_TRIP_COOLDOWN_MIN", KIND_INT, 120, GROUP_EVT_TRIP,
            "Délai entre deux départs (min)", "Compté depuis le départ précédent.",
            0, DAY_MIN, npc_var=".trip_cooldown", npc_scale=MINUTE_S),
    Tunable("EVT_TRIP_MIN_MIN", KIND_INT, 10, GROUP_EVT_TRIP,
            "Absence la plus courte (min)", "La durée est tirée entre les deux.",
            1, DAY_MIN, npc_var=".trip_sleep_min", npc_scale=MINUTE_MS),
    Tunable("EVT_TRIP_MAX_MIN", KIND_INT, 30, GROUP_EVT_TRIP,
            "Absence la plus longue (min)", "Au moins la plus courte.",
            1, DAY_MIN, npc_var=".trip_sleep_max", npc_scale=MINUTE_MS),
    Tunable("EVT_PVP_CHANCE", KIND_FLOAT, 1.0, GROUP_EVT_PVP,
            "Chance de défi (%)", DRAW_HELP, 0, 100, npc_var=".pvp_chance", npc_scale=PERMILLE),
    Tunable("EVT_PVP_COOLDOWN_MIN", KIND_INT, 180, GROUP_EVT_PVP,
            "Délai entre deux défis (min)", "Compté depuis le défi précédent.",
            0, DAY_MIN, npc_var=".pvpcd", npc_scale=MINUTE_S),
    Tunable("EVT_PVP_DURATION_MIN", KIND_INT, 5, GROUP_EVT_PVP,
            "Durée du défi (min)", "Au-delà, il rentre invaincu.",
            1, 120, npc_var=".pvp_duree", npc_scale=MINUTE_MS),
    Tunable("EVT_PVP_POINTS", KIND_INT, 10, GROUP_EVT_PVP,
            "Points d'event pour l'avoir tué", "Au joueur qui porte le coup fatal.",
            1, 1000, npc_var="$@sting_pvp_points"),
    Tunable("EVT_MVP_CHANCE", KIND_FLOAT, 100.0, GROUP_EVT_MVP,
            "Chance de chasse (%)", "Tirée une fois à chaque MVP tué, le délai passé. 0 : jamais.",
            0, 100, npc_var="$@sting_mvp_chance", npc_scale=PERMILLE),
    Tunable("EVT_MVP_COOLDOWN_MIN", KIND_INT, 180, GROUP_EVT_MVP,
            "Délai entre deux chasses (min)", "Compté depuis la fin de la précédente.",
            0, DAY_MIN, npc_var="$@sting_mvp_cooldown", npc_scale=MINUTE_S),
    Tunable("EVT_MVP_LEAD_MIN", KIND_INT, 2, GROUP_EVT_MVP,
            "Départ avant la réapparition (min)", "Il part surveiller la tombe ce temps avant.",
            0, 60, npc_var=".mvp_avance", npc_scale=MINUTE_S),
    Tunable("EVT_MVP_TIMEOUT_MIN", KIND_INT, 180, GROUP_EVT_MVP,
            "Abandon si le MVP survit (min)", "Compté depuis sa réapparition. La carte reste en PvP jusque-là.",
            5, DAY_MIN, npc_var=".mvp_abandon", npc_scale=MINUTE_S),
    Tunable("EVT_MVP_POINTS", KIND_INT, 5, GROUP_EVT_MVP,
            "Points d'event pour le MVP", "Au joueur qui tue le MVP pendant la chasse.",
            1, 1000, npc_var="$@sting_mvp_points"),
    Tunable("EVT_MVP_BOT_POINTS", KIND_INT, 5, GROUP_EVT_MVP,
            "Points d'event pour le bot", "Au joueur qui tue le bot pendant la chasse.",
            1, 1000, npc_var="$@sting_mvp_bot_points"),
    Tunable("EVT_GRUDGE_WINDOW_MIN", KIND_INT, 10, GROUP_EVT_GRUDGE,
            "Rancune (min)", "Il s'en prend au tueur qui revient en ville dans ce délai. 0 : jamais.",
            0, DAY_MIN, npc_var=".mvp_rancune", npc_scale=MINUTE_S),
    Tunable("EVT_GRUDGE_COOLDOWN_MIN", KIND_INT, 240, GROUP_EVT_GRUDGE,
            "Délai entre deux reproches (min)", "Tous joueurs confondus.",
            0, DAY_MIN, npc_var=".mvp_cd", npc_scale=MINUTE_S),
)
TUNABLE_BY_KEY = {t.key: t for t in TUNABLES + NPC_TUNABLES}
# Le formulaire « Réglages » : les interrupteurs sont en tête de l'onglet et
# s'appliquent au clic, sans passer par « Enregistrer ».
FORM_TUNABLES = tuple(t for t in TUNABLES if t.kind != KIND_SWITCH)


def parse_env_text(text):
    """Les affectations actives de moonbot.env : {clé: texte brut}.
    La dernière l'emporte, comme au chargement du service."""
    values = {}
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith(COMMENT_PREFIX) or ASSIGN not in stripped:
            continue
        key, _, raw = stripped.partition(ASSIGN)
        values[key.strip()] = raw.strip()
    return values


def tunable_values(env, on_error=None, tunables=TUNABLES):
    """{clé: valeur} de chaque réglage de `tunables`, lu dans `env` (moonbot.env ou
    os.environ) ; défaut si absent ou illisible. `on_error(message)` apprend
    chaque valeur écartée."""
    values = {}
    for tunable in tunables:
        raw = env.get(tunable.key)
        if raw is None:
            values[tunable.key] = tunable.default
            continue
        try:
            values[tunable.key] = tunable.parse(raw)
        except ValueError as exc:
            if on_error is not None:
                on_error(f"{tunable.key} : {exc} — défaut {tunable.default!r} gardé")
            values[tunable.key] = tunable.default
    return values


def _assigned_key(line):
    stripped = line.strip()
    if not stripped or stripped.startswith(COMMENT_PREFIX) or ASSIGN not in stripped:
        return None
    return stripped.partition(ASSIGN)[0].strip()


def _commented_key(line):
    """La clé d'une affectation mise en commentaire (« #LLM_TOP_K=40 »)."""
    stripped = line.strip()
    if not stripped.startswith(COMMENT_PREFIX):
        return None
    body = stripped.lstrip(COMMENT_PREFIX).strip()
    key, sep, _ = body.partition(ASSIGN)
    key = key.strip()
    return key if sep and key.isidentifier() else None


def update_env_text(text, changes):
    """moonbot.env réécrit avec `changes` : {clé: texte} pose la valeur,
    {clé: None} retire l'affectation (le défaut reprend).

    Le reste du fichier — commentaires, secrets, ordre — ne bouge pas. Une
    clé déjà affectée est réécrite sur place ; sinon elle s'écrit sous sa
    version commentée s'il y en a une, sinon en fin de fichier. Une clé
    retirée devient commentaire, pour qu'on retrouve l'ancienne valeur.
    """
    out = []
    written = set()
    for line in text.splitlines():
        key = _assigned_key(line)
        if key not in changes:
            out.append(line)
        elif changes[key] is None or key in written:
            # Retirée, ou affectée plus haut : une seconde affectation
            # l'emporterait au chargement, elle devient commentaire.
            out.append(COMMENT_PREFIX + line.strip())
        else:
            out.append(f"{key}{ASSIGN}{changes[key]}")
            written.add(key)
    to_add = {k: v for k, v in changes.items() if v is not None and k not in written}
    if not to_add:
        return "\n".join(out) + "\n"
    placed = []
    for index in range(len(out) - 1, -1, -1):
        key = _commented_key(out[index])
        if key in to_add and key not in placed:
            out.insert(index + 1, f"{key}{ASSIGN}{to_add[key]}")
            placed.append(key)
    remaining = [k for k in to_add if k not in placed]
    if remaining:
        if out and out[-1].strip():
            out.append("")
        out.extend(f"{key}{ASSIGN}{to_add[key]}" for key in remaining)
    return "\n".join(out) + "\n"


def validate_changes(changes):
    """Les erreurs de `changes` ({clé: texte ou None}), une par réglage en
    faute ; liste vide si tout se lit. Une clé inconnue est une erreur : on
    n'écrit pas dans moonbot.env ce que personne ne lira."""
    errors = []
    for key, raw in changes.items():
        tunable = TUNABLE_BY_KEY.get(key)
        if tunable is None:
            errors.append(f"{key} : réglage inconnu")
            continue
        if raw is None:
            continue
        if "\n" in raw or "\r" in raw:
            errors.append(f"{key} : une seule ligne")
            continue
        try:
            tunable.parse(raw)
        except ValueError as exc:
            errors.append(f"{key} : {exc}")
    return errors


def conflicts(values):
    """Les réglages lisibles un à un mais incompatibles entre eux."""
    shortest, longest = values.get("EVT_TRIP_MIN_MIN"), values.get("EVT_TRIP_MAX_MIN")
    if shortest is not None and longest is not None and shortest > longest:
        return [f"EVT_TRIP_MAX_MIN : {longest} min, sous l'absence la plus courte ({shortest} min)"]
    return []


def missing_canaries(prompt):
    return [c for c in PROMPT_CANARIES if c not in prompt]


def parse_figures(text):
    """Les notes d'identité ({pseudo normalisé: note}) d'un texte JSON, ou
    ValueError. Les pseudos se comparent normalisés (minuscules, lettres et
    chiffres seuls) : voir normalize_name."""
    data = json.loads(text)
    if not isinstance(data, dict):
        raise ValueError("un objet JSON {pseudo: note} est attendu")
    figures = {}
    for name, note in data.items():
        if not isinstance(name, str) or not isinstance(note, str):
            raise ValueError("pseudos et notes sont des chaînes")
        key = normalize_name(name)
        if not key:
            raise ValueError(f"pseudo vide une fois normalisé : {name!r}")
        if note.strip():
            figures[key] = note.strip()
    return figures


def normalize_name(player):
    """Pseudo réduit à ses minuscules et chiffres : « !Stingor » vaut
    « stingor », comme le compare le service."""
    return "".join(c for c in player.lower() if c.isascii() and c.isalnum())
