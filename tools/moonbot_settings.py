"""Les réglages de Sting-Bot (moonbot_service.py) que l'on retouche à chaud.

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
TUNABLE_BY_KEY = {t.key: t for t in TUNABLES}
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


def tunable_values(env, on_error=None):
    """{clé: valeur} de chaque réglage, lu dans `env` (moonbot.env ou
    os.environ) ; défaut si absent ou illisible. `on_error(message)` apprend
    chaque valeur écartée."""
    values = {}
    for tunable in TUNABLES:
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
