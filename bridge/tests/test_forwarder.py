import base64
import http.server
import json
import os
import sys
import threading
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import hr_bridge  # noqa: E402


class FakeClock:
    def __init__(self): self.t = 100.0
    def __call__(self): return self.t


def make(clock=None, **kw):
    sent = []
    fwd = hr_bridge.Forwarder("http://board.local/", post=lambda e, h, b: sent.append((e, h, json.loads(b))),
                              clock=clock or FakeClock(), log=lambda *_: None, **kw)
    return fwd, sent


class ForwarderTests(unittest.TestCase):
    def test_sends_json_to_api_hr(self):
        fwd, sent = make()
        self.assertTrue(fwd.submit(142))
        endpoint, headers, body = sent[0]
        self.assertEqual(endpoint, "http://board.local/api/hr")
        self.assertEqual(body, {"bpm": 142})
        self.assertEqual(headers["Content-Type"], "application/json")
        self.assertNotIn("Authorization", headers)

    def test_basic_auth_header(self):
        fwd, sent = make(password="s3cret")
        fwd.submit(100)
        token = sent[0][1]["Authorization"].split()[1]
        self.assertEqual(base64.b64decode(token).decode(), "admin:s3cret")

    def test_rate_limited(self):
        clock = FakeClock()
        fwd, sent = make(clock=clock, min_interval=1.0)
        self.assertTrue(fwd.submit(100))
        clock.t += 0.4
        self.assertFalse(fwd.submit(101))   # too soon
        clock.t += 0.7
        self.assertTrue(fwd.submit(102))
        self.assertEqual([s[2]["bpm"] for s in sent], [100, 102])

    def test_rejects_invalid_readings(self):
        fwd, sent = make()
        for bad in (0, 29, 251, -5, None, "abc"):
            self.assertFalse(fwd.submit(bad), bad)
        self.assertEqual(sent, [])
        self.assertTrue(fwd.submit(30))
        self.assertTrue(make()[0].submit(250))

    def test_network_errors_do_not_raise(self):
        def boom(*a): raise OSError("unreachable")
        fwd = hr_bridge.Forwarder("http://x", post=boom, clock=FakeClock(), log=lambda *_: None)
        self.assertFalse(fwd.submit(120))
        self.assertEqual(fwd.errors, 1)

    def test_simulated_bpm_in_range_and_moves(self):
        vals = [hr_bridge.simulated_bpm(t) for t in range(0, 91, 5)]
        self.assertTrue(all(95 <= v <= 165 for v in vals))
        self.assertGreater(max(vals) - min(vals), 50)


class _Handler(http.server.BaseHTTPRequestHandler):
    received = []
    def log_message(self, *a): pass
    def do_POST(self):
        n = int(self.headers["Content-Length"])
        _Handler.received.append((self.path, json.loads(self.rfile.read(n))))
        self.send_response(200); self.send_header("Content-Length", "2"); self.end_headers()
        self.wfile.write(b"{}")


class EndToEnd(unittest.TestCase):
    def test_real_http_post(self):
        srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), _Handler)
        threading.Thread(target=srv.serve_forever, daemon=True).start()
        try:
            _Handler.received.clear()
            fwd = hr_bridge.Forwarder(f"http://127.0.0.1:{srv.server_address[1]}")
            self.assertTrue(fwd.submit(133))
            self.assertEqual(_Handler.received, [("/api/hr", {"bpm": 133})])
        finally:
            srv.shutdown()
            srv.server_close()


if __name__ == "__main__":
    unittest.main()
