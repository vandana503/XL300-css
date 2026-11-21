#!/usr/bin/env python3
"""css_tester server - bench / test tool, not deployable.

Runs the css_tester process (DDS <-> JSON lines), keeps its latest state and serves the page in public/:
  GET  /            the tester page
  GET  /events      Server-Sent Events: 'status' (tester up/down) and 'state' (5 Hz snapshot of CSS outputs, commands and degraded conditions)
  POST /api/cmd     one JSON command (see README "Protocol"); forwarded to the tester's stdin, answered with {"ok": true}
Python standard library only (the SDK image has python3).

usage: server.py [--port 8098] [--tester build/css_tester] [--node-agent]
Domain: XL300_DOMAIN_ID; QoS: XL300_QOS_FILE.
"""
import argparse
import json
import os
import queue
import signal
import subprocess
import sys
import threading
import time
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
PUBLIC = os.path.join(HERE, "public")
VERSION = "0.1.0"


def frame(event, data):
    return f"event: {event}\ndata: {data}\n\n".encode()


class Hub:
    def __init__(self):
        self.lock = threading.Lock()
        self.clients = set()
        self.latest = None
        self.status = {"tester": "starting", "version": VERSION}
        self.proc = None

    def publish(self, f, keep=False):
        with self.lock:
            if keep:
                self.latest = f
            for q in list(self.clients):
                try:
                    q.put_nowait(f)
                except queue.Full:
                    pass

    def set_status(self, **kw):
        self.status.update(kw)
        self.publish(frame("status", json.dumps(self.status)))

    def attach(self):
        q = queue.Queue(200)
        with self.lock:
            q.put_nowait(frame("status", json.dumps(self.status)))
            if self.latest:
                q.put_nowait(self.latest)
            self.clients.add(q)
        return q

    def detach(self, q):
        with self.lock:
            self.clients.discard(q)

    def send(self, obj):
        p = self.proc
        if p is None or p.poll() is not None or p.stdin is None:
            return False
        try:
            p.stdin.write((json.dumps(obj) + "\n").encode())
            p.stdin.flush()
            return True
        except OSError:
            return False


def run_tester(hub, cmd):
    while True:
        hub.set_status(tester="starting")
        try:
            hub.proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=sys.stderr)
        except OSError as e:
            hub.set_status(tester="error: %s" % e)
            time.sleep(2)
            continue
        hub.set_status(tester="running")
        for line in hub.proc.stdout:
            line = line.decode(errors="replace").strip()
            if line.startswith("{"):
                hub.publish(frame("state", line), keep=True)
        hub.proc.wait()
        hub.set_status(tester="exited (%s), restarting" % hub.proc.returncode)
        time.sleep(2)


MESSAGES = os.path.join(HERE, "messages")  # one JSON file per message type of the TMS (class, acknowledged, report); read at every request, edit them freely


def message_files():
    """[{name, class, acknowledged, comment}] of the files of messages/, ordered by class and name"""
    out = []
    try:
        names = sorted(f[:-5] for f in os.listdir(MESSAGES) if f.endswith(".json"))
    except OSError:
        names = []
    for n in names:
        try:
            with open(os.path.join(MESSAGES, n + ".json"), encoding="utf-8") as f:
                d = json.load(f)
            out.append({"name": n, "class": d.get("class", "P1"), "acknowledged": bool(d.get("acknowledged", False)), "comment": str(d.get("_comment", "")).split(". class and")[0]})
        except (OSError, ValueError):
            out.append({"name": n, "class": "?", "acknowledged": False, "comment": "the file is not valid JSON"})
    out.sort(key=lambda m: (m["class"], m["name"]))
    return out


def make_handler(hub):
    class Handler(SimpleHTTPRequestHandler):
        def __init__(self, *a, **kw):
            super().__init__(*a, directory=PUBLIC, **kw)

        def log_message(self, fmt, *args):
            pass

        def end_headers(self):
            # the page is a live view: the browser must not keep, restore or cache any of it or of its API
            self.send_header("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0")
            self.send_header("Pragma", "no-cache")
            self.send_header("Expires", "0")
            super().end_headers()

        def do_GET(self):
            if self.path == "/events":
                self.send_response(200)
                self.send_header("Content-Type", "text/event-stream")
                self.end_headers()
                q = hub.attach()
                try:
                    while True:
                        try:
                            self.wfile.write(q.get(timeout=15))
                        except queue.Empty:
                            self.wfile.write(b": keepalive\n\n")
                        self.wfile.flush()
                except (BrokenPipeError, ConnectionResetError, OSError):
                    pass
                finally:
                    hub.detach(q)
                return
            if self.path == "/api/messages" or self.path.startswith("/api/messages/"):
                if self.path == "/api/messages":
                    body = json.dumps(message_files()).encode()
                else:
                    name = self.path[len("/api/messages/"):]
                    if not name.replace("_", "").isalnum():
                        self.send_error(404)
                        return
                    try:
                        with open(os.path.join(MESSAGES, name + ".json"), "rb") as f:
                            body = f.read()
                    except OSError:
                        self.send_error(404)
                        return
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return
            super().do_GET()

        def do_POST(self):
            if self.path != "/api/cmd":
                self.send_error(404)
                return
            try:
                n = int(self.headers.get("Content-Length", "0"))
                obj = json.loads(self.rfile.read(n) or b"{}")
                ok = hub.send(obj)
            except (ValueError, OSError):
                ok = False
            body = json.dumps({"ok": ok}).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

    return Handler


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=8098)
    ap.add_argument("--tester", default=os.path.join(HERE, "build", "css_tester"))
    ap.add_argument("--node-agent", action="store_true", help="publish node agent heartbeats so a replicated css becomes ACTIVE")
    a = ap.parse_args()
    hub = Hub()
    cmd = [a.tester] + (["--node-agent"] if a.node_agent else [])
    threading.Thread(target=run_tester, args=(hub, cmd), daemon=True).start()
    srv = ThreadingHTTPServer(("0.0.0.0", a.port), make_handler(hub))
    srv.daemon_threads = True

    def stop(*_):
        if hub.proc and hub.proc.poll() is None:
            hub.proc.terminate()
        os._exit(0)

    signal.signal(signal.SIGTERM, stop)
    signal.signal(signal.SIGINT, stop)
    print("css_tester page on http://localhost:%d (domain %s)" % (a.port, os.environ.get("XL300_DOMAIN_ID", "contract default")), flush=True)
    srv.serve_forever()


if __name__ == "__main__":
    main()
