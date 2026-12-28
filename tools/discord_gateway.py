"""La connexion directe à Discord (« Gateway »), pour le relais de moonbot_service.py.

Discord y annonce chaque message à l'instant où il est posté. La connexion ne
sert qu'à RÉVEILLER le relais : le message lui-même se lit toujours par l'API,
après le dernier déjà traité. Une annonce perdue ne perd donc aucun message, et
l'intention privilégiée « Message Content » n'est pas requise ici.

Sans la bibliothèque `websockets`, ou connexion coupée, le relais relève le salon
à intervalle fixe (DISCORD_POLL_SEC) :

    tools/.venv/bin/pip install "websockets>=15"
"""
import json
import random
import sys
import threading
import time

try:
    from websockets.exceptions import ConnectionClosed
    from websockets.sync.client import connect as ws_connect
except ImportError:
    ConnectionClosed = None
    ws_connect = None

GATEWAY_URL = "wss://gateway.discord.gg"
GATEWAY_QUERY = "/?v=10&encoding=json"

OP_DISPATCH = 0
OP_HEARTBEAT = 1
OP_IDENTIFY = 2
OP_RESUME = 6
OP_RECONNECT = 7
OP_INVALID_SESSION = 9
OP_HELLO = 10
OP_HEARTBEAT_ACK = 11

INTENT_GUILD_MESSAGES = 1 << 9

# Jeton refusé, version ou intentions invalides : insister ne changerait rien.
FATAL_CLOSE_CODES = frozenset({4004, 4010, 4011, 4012, 4013, 4014})
# La session n'existe plus côté Discord : il faut en ouvrir une neuve.
SESSION_LOST_CLOSE_CODES = frozenset({4007, 4009})
# Fermer avec un code autre que 1000 et 1001 garde la session reprenable.
RESUMABLE_CLOSE_CODE = 4000

OPEN_TIMEOUT_SEC = 10
BACKOFF_MIN_SEC = 1.0
BACKOFF_MAX_SEC = 60.0
# Une connexion qui a tenu ce temps remet l'attente de reconnexion à son minimum.
STABLE_SEC = 60.0


class _Reconnect(Exception):
    pass


class DiscordGateway:
    """Une connexion tenue par son propre fil, rétablie seule."""

    def __init__(self, token, channel_id, ssl_context=None, log=None, connect=None):
        self._token = token
        self._channel_id = str(channel_id)
        self._ssl_context = ssl_context
        self._log = log or (lambda text: print(text, file=sys.stderr))
        self._connect = connect or ws_connect
        self._wake = threading.Event()
        self._sequence = None
        self._session_id = ""
        self._resume_url = ""
        self.connected = False
        # Le dernier message annoncé dans le salon, bots et webhooks exceptés.
        self.latest_message_id = 0

    def start(self):
        """Faux si `websockets` manque : le relais reste à la relève périodique."""
        if self._connect is None:
            return False
        threading.Thread(target=self._run, name="discord-gateway", daemon=True).start()
        return True

    def wait(self, timeout_sec):
        """Rend la main dès qu'il y a du nouveau, au plus tard après timeout_sec."""
        self._wake.wait(timeout_sec)
        self._wake.clear()

    # ── Le fil ───────────────────────────────────────────────────────────────
    def _run(self):
        backoff = BACKOFF_MIN_SEC
        while True:
            opened_at = time.monotonic()
            try:
                self._session()
            except _Reconnect as e:
                reason = str(e)
            except Exception as e:
                code = self._close_code(e)
                if code in FATAL_CLOSE_CODES:
                    self._set_connected(False)
                    self._log(f"[Discord] connexion directe refusée ({code}) : relève périodique")
                    return
                if code in SESSION_LOST_CLOSE_CODES:
                    self._forget_session()
                reason = f"{type(e).__name__} {e}"
            self._set_connected(False)
            if time.monotonic() - opened_at >= STABLE_SEC:
                backoff = BACKOFF_MIN_SEC
            self._log(f"[Discord] connexion directe coupée ({reason}), reprise dans {backoff:.0f} s")
            time.sleep(backoff + random.random())
            backoff = min(backoff * 2, BACKOFF_MAX_SEC)

    @staticmethod
    def _close_code(error):
        if ConnectionClosed is None or not isinstance(error, ConnectionClosed):
            return None
        return error.rcvd.code if error.rcvd else None

    def _session(self):
        url = (self._resume_url or GATEWAY_URL) + GATEWAY_QUERY
        # Discord a son propre battement : celui de la bibliothèque est coupé.
        ws = self._connect(url, ssl=self._ssl_context, open_timeout=OPEN_TIMEOUT_SEC,
                           ping_interval=None, max_size=None)
        try:
            hello = json.loads(ws.recv(timeout=OPEN_TIMEOUT_SEC))
            if hello.get("op") != OP_HELLO:
                raise _Reconnect("accueil inattendu")
            interval = hello["d"]["heartbeat_interval"] / 1000.0
            self._greet(ws)
            # Le premier battement part à un instant tiré au sort, comme Discord le demande.
            next_beat = time.monotonic() + interval * random.random()
            acked = True
            while True:
                now = time.monotonic()
                if now >= next_beat:
                    if not acked:
                        raise _Reconnect("battement sans réponse")
                    self._send(ws, OP_HEARTBEAT, self._sequence)
                    acked = False
                    next_beat = now + interval
                try:
                    raw = ws.recv(timeout=max(0.0, next_beat - time.monotonic()))
                except TimeoutError:
                    continue
                frame = json.loads(raw)
                op = frame.get("op")
                if op == OP_HEARTBEAT_ACK:
                    acked = True
                elif op == OP_HEARTBEAT:
                    self._send(ws, OP_HEARTBEAT, self._sequence)
                else:
                    self._handle(frame)
        finally:
            ws.close(RESUMABLE_CLOSE_CODE)

    @staticmethod
    def _send(ws, op, data):
        ws.send(json.dumps({"op": op, "d": data}))

    def _greet(self, ws):
        if self._session_id:
            self._send(ws, OP_RESUME, {
                "token": self._token, "session_id": self._session_id, "seq": self._sequence})
            return
        self._send(ws, OP_IDENTIFY, {
            "token": self._token,
            "intents": INTENT_GUILD_MESSAGES,
            "properties": {"os": sys.platform, "browser": "moonbot", "device": "moonbot"},
        })

    def _handle(self, frame):
        op = frame.get("op")
        if op == OP_RECONNECT:
            raise _Reconnect("demandée par Discord")
        if op == OP_INVALID_SESSION:
            if not frame.get("d"):
                self._forget_session()
            raise _Reconnect("session invalide")
        if op != OP_DISPATCH:
            return
        if frame.get("s") is not None:
            self._sequence = frame["s"]
        event, data = frame.get("t"), frame.get("d") or {}
        if event == "READY":
            self._session_id = data.get("session_id", "")
            self._resume_url = data.get("resume_gateway_url", "")
        if event in ("READY", "RESUMED"):
            self._set_connected(True)
            self._log("[Discord] connexion directe établie")
        elif event == "MESSAGE_CREATE":
            self._on_message(data)

    def _on_message(self, message):
        if str(message.get("channel_id")) != self._channel_id:
            return
        # Nos propres webhooks : le relais les saute, inutile de le réveiller.
        if (message.get("author") or {}).get("bot"):
            return
        self.latest_message_id = max(self.latest_message_id, int(message["id"]))
        self._wake.set()

    def _forget_session(self):
        self._session_id = ""
        self._resume_url = ""
        self._sequence = None

    def _set_connected(self, connected):
        if self.connected != connected:
            self.connected = connected
            self._wake.set()


class PollPacer:
    """Dit quand lire le salon.

    Connexion établie : à l'annonce d'un message, et de loin en loin par sûreté.
    Connexion coupée : à intervalle fixe.
    """
    # Écart entre deux lectures : Discord en admet environ cinq en cinq secondes.
    MIN_GAP_SEC = 1.0
    SAFETY_SEC = 30.0
    # Un message effacé avant d'être lu ne doit pas faire relire le salon sans fin.
    MAX_TRIES = 3

    def __init__(self):
        self._last_poll = float("-inf")
        self._was_connected = False
        self._target = 0
        self._tries = 0

    def due(self, now, connected, latest_id, cursor_id, poll_sec):
        since = now - self._last_poll
        if not connected:
            self._was_connected = False
            return since >= poll_sec
        if since < self.MIN_GAP_SEC:
            return False
        if not self._was_connected:
            # Ce qui s'est dit pendant la coupure n'a pas été annoncé.
            self._was_connected = True
            return True
        if latest_id != self._target:
            self._target, self._tries = latest_id, 0
        if latest_id > cursor_id and self._tries < self.MAX_TRIES:
            self._tries += 1
            return True
        return since >= self.SAFETY_SEC

    def polled(self, now):
        self._last_poll = now
