"""Les essais de la connexion directe à Discord, sans Discord : un faux serveur
local joue le protocole.

    python3 tools/discord_gateway_test.py
"""
import json
import logging
import os
import sys
import threading
import time
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import discord_gateway as dg  # noqa: E402

try:
    from websockets.sync.server import serve
except ImportError:
    serve = None

CHANNEL = "42"
WAIT_SEC = 5.0
# Les coupures voulues par les essais ne sont pas des pannes à raconter.
logging.getLogger("websockets").setLevel(logging.CRITICAL + 1)


def message(message_id, channel=CHANNEL, bot=False):
    return {"op": 0, "s": message_id, "t": "MESSAGE_CREATE",
            "d": {"id": str(message_id), "channel_id": channel, "author": {"bot": bot}}}


def until(condition):
    deadline = time.monotonic() + WAIT_SEC
    while time.monotonic() < deadline:
        if condition():
            return True
        time.sleep(0.01)
    return False


@unittest.skipIf(serve is None, "websockets absent")
class GatewayTest(unittest.TestCase):
    def setUp(self):
        self._backoff = dg.BACKOFF_MIN_SEC
        dg.BACKOFF_MIN_SEC = 0.01
        self.greetings = []
        self.beats = []
        self.scripts = []          # une fonction par connexion successive
        self.heartbeat_ms = 60000
        self.logs = []
        self.server = serve(self._serve, "127.0.0.1", 0)
        self.url = f"ws://127.0.0.1:{self.server.socket.getsockname()[1]}"
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def tearDown(self):
        dg.BACKOFF_MIN_SEC = self._backoff
        self.server.shutdown()

    def _serve(self, ws):
        ws.send(json.dumps({"op": 10, "d": {"heartbeat_interval": self.heartbeat_ms}}))
        # Le battement peut précéder la présentation, jamais la remplacer.
        greeting = json.loads(ws.recv())
        self.greetings.append(greeting)
        script = self.scripts.pop(0) if self.scripts else None
        if script:
            script(ws)
        for raw in ws:
            frame = json.loads(raw)
            if frame["op"] == dg.OP_HEARTBEAT:
                self.beats.append(frame["d"])
                ws.send(json.dumps({"op": dg.OP_HEARTBEAT_ACK}))

    def _start(self):
        from websockets.sync.client import connect
        gateway = dg.DiscordGateway(
            "jeton", CHANNEL, log=self.logs.append,
            connect=lambda _url, ssl=None, **kw: connect(self.url, **kw))
        self.assertTrue(gateway.start())
        return gateway

    def _ready(self, ws):
        ws.send(json.dumps({"op": 0, "s": 1, "t": "READY",
                            "d": {"session_id": "abc", "resume_gateway_url": self.url}}))

    def test_un_message_du_salon_reveille(self):
        def script(ws):
            self._ready(ws)
            ws.send(json.dumps(message(100, channel="7")))
            ws.send(json.dumps(message(101, bot=True)))
            ws.send(json.dumps(message(99)))
        self.scripts = [script]
        gateway = self._start()
        self.assertTrue(until(lambda: gateway.latest_message_id == 99))
        self.assertTrue(gateway.connected)
        self.assertEqual(self.greetings[0]["op"], dg.OP_IDENTIFY)
        started = time.monotonic()
        gateway.wait(WAIT_SEC)
        self.assertLess(time.monotonic() - started, 1.0)

    def test_une_coupure_reprend_la_session(self):
        def script(ws):
            self._ready(ws)
            ws.send(json.dumps(message(5)))
            ws.send(json.dumps({"op": dg.OP_RECONNECT}))
        self.scripts = [script]
        self._start()
        self.assertTrue(until(lambda: len(self.greetings) == 2))
        self.assertEqual(self.greetings[1]["op"], dg.OP_RESUME)
        self.assertEqual(self.greetings[1]["d"]["session_id"], "abc")
        self.assertEqual(self.greetings[1]["d"]["seq"], 5)

    def test_une_session_invalide_repart_de_zero(self):
        def script(ws):
            self._ready(ws)
            ws.send(json.dumps({"op": dg.OP_INVALID_SESSION, "d": False}))
        self.scripts = [script]
        self._start()
        self.assertTrue(until(lambda: len(self.greetings) == 2))
        self.assertEqual(self.greetings[1]["op"], dg.OP_IDENTIFY)

    def test_un_jeton_refuse_n_insiste_pas(self):
        self.scripts = [lambda ws: ws.close(4004)]
        gateway = self._start()
        self.assertTrue(until(lambda: any("refusée" in line for line in self.logs)))
        time.sleep(0.2)
        self.assertEqual(len(self.greetings), 1)
        self.assertFalse(gateway.connected)

    def test_le_battement_continue(self):
        self.heartbeat_ms = 50
        self.scripts = [self._ready]
        gateway = self._start()
        self.assertTrue(until(lambda: len(self.beats) >= 3))
        self.assertTrue(gateway.connected)
        self.assertEqual(len(self.greetings), 1)


class PacerTest(unittest.TestCase):
    def setUp(self):
        self.pacer = dg.PollPacer()

    def _due(self, now, latest=0, cursor=0, connected=True):
        due = self.pacer.due(now, connected, latest, cursor, 2.0)
        if due:
            self.pacer.polled(now)
        return due

    def test_coupee_a_intervalle_fixe(self):
        self.assertTrue(self._due(0, connected=False))
        self.assertFalse(self._due(1.9, connected=False))
        self.assertTrue(self._due(2.0, connected=False))

    def test_etablie_a_l_annonce(self):
        self.assertTrue(self._due(0))                       # rattrapage
        self.assertFalse(self._due(10))
        self.assertTrue(self._due(10.1, latest=5))
        self.assertFalse(self._due(11.5, latest=5, cursor=5))

    def test_une_rafale_est_espacee(self):
        self._due(0)
        self.assertTrue(self._due(5, latest=5))
        self.assertFalse(self._due(5.3, latest=6, cursor=5))
        self.assertTrue(self._due(6.1, latest=6, cursor=5))

    def test_un_message_efface_n_insiste_pas(self):
        self._due(0)
        tries = sum(self._due(2.0 * i, latest=9, cursor=1) for i in range(1, 12))
        self.assertEqual(tries, dg.PollPacer.MAX_TRIES)

    def test_lecture_de_surete(self):
        self._due(0)
        self.assertTrue(self._due(dg.PollPacer.SAFETY_SEC))

    def test_retour_de_connexion_rattrape(self):
        self._due(0)
        self._due(10, connected=False)
        self.assertTrue(self._due(11.5))


if __name__ == "__main__":
    unittest.main()
