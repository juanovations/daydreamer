"""Tests fetch_loop.py against a fake ACE-Step API server on localhost."""

import http.server
import json
import os
import socket
import tempfile
import threading
import unittest

import fetch_loop

AUDIO = b"RIFF fake wav bytes"


class FakeAceStep(http.server.BaseHTTPRequestHandler):
    polls_before_done = 1
    fail = False
    requests = []

    def log_message(self, *args):
        pass

    def reply(self, data, code=200, error=None):
        body = json.dumps({"data": data, "code": code, "error": error}).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        length = int(self.headers["Content-Length"])
        body = json.loads(self.rfile.read(length))
        FakeAceStep.requests.append((self.path, body, self.headers.get("Authorization")))
        if self.path == "/release_task":
            self.reply({"task_id": "t1", "status": "queued"})
        elif self.path == "/query_result":
            if FakeAceStep.polls_before_done > 0:
                FakeAceStep.polls_before_done -= 1
                self.reply([{"task_id": "t1", "status": 0, "result": "[]"}])
                return
            status = 2 if FakeAceStep.fail else 1
            result = json.dumps([{"file": "/v1/audio?path=%2Ftmp%2Fa.wav", "metas": {"bpm": 90}}])
            self.reply([{"task_id": "t1", "status": status, "result": result}])

    def do_GET(self):
        FakeAceStep.requests.append((self.path, None, self.headers.get("Authorization")))
        self.send_response(200)
        self.end_headers()
        self.wfile.write(AUDIO)


class LoopSecondsTest(unittest.TestCase):
    def test_keeps_requested_bars_when_long_enough(self):
        self.assertEqual(fetch_loop.loop_seconds(90, 8, 4), (8, 8 * 4 * 60 / 90))

    def test_adds_bars_to_reach_server_minimum(self):
        # one bar at 120 BPM is 2 s, so 5 bars are needed for 10 s
        self.assertEqual(fetch_loop.loop_seconds(120, 2, 4), (5, 10.0))

    def test_rejects_loops_over_server_maximum(self):
        with self.assertRaises(fetch_loop.FetchError):
            fetch_loop.loop_seconds(30, 200, 4)


class FetchLoopTest(unittest.TestCase):
    def setUp(self):
        FakeAceStep.polls_before_done = 1
        FakeAceStep.fail = False
        FakeAceStep.requests = []
        self.server = http.server.HTTPServer(("127.0.0.1", 0), FakeAceStep)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.url = "http://127.0.0.1:%d" % self.server.server_port
        self.tmp = tempfile.TemporaryDirectory()
        fetch_loop.POLL_SECONDS = 0.01

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.tmp.cleanup()

    def test_submits_polls_and_saves_audio(self):
        out = os.path.join(self.tmp.name, "loops", "keys.wav")
        bars, bpm = fetch_loop.fetch_loop(self.url, "soft keys", 90, 8, 4, out, api_key="k")
        self.assertEqual((bars, bpm), (8, 90))
        with open(out, "rb") as handle:
            self.assertEqual(handle.read(), AUDIO)
        path, body, auth = FakeAceStep.requests[0]
        self.assertEqual(path, "/release_task")
        self.assertEqual(body["bpm"], 90)
        self.assertEqual(body["audio_format"], "wav")
        self.assertAlmostEqual(body["audio_duration"], 8 * 4 * 60 / 90)
        self.assertEqual(auth, "Bearer k")
        self.assertEqual(FakeAceStep.requests[-1][0], "/v1/audio?path=%2Ftmp%2Fa.wav")

    def test_failed_generation_raises(self):
        FakeAceStep.fail = True
        with self.assertRaises(fetch_loop.FetchError):
            fetch_loop.fetch_loop(self.url, "x", 90, 8, 4, os.path.join(self.tmp.name, "a.wav"))

    def test_unreachable_server_raises(self):
        with socket.socket() as probe:
            probe.bind(("127.0.0.1", 0))
            closed_port = probe.getsockname()[1]
        with self.assertRaises(fetch_loop.FetchError):
            fetch_loop.call("http://127.0.0.1:%d" % closed_port, "/health", timeout=1)

    def test_main_returns_error_code_on_failure(self):
        FakeAceStep.fail = True
        out = os.path.join(self.tmp.name, "a.wav")
        code = fetch_loop.main(["--server", self.url, "--prompt", "x", "--bpm", "90",
                                "--out", out])
        self.assertEqual(code, 1)


if __name__ == "__main__":
    unittest.main()
