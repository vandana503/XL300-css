#!/usr/bin/env python3
"""A ROC made with pymavlink (independent of the C library of the css), signing MAVLink 2, against a running css on UDP.
It checks both directions of the signing:
  - the signed frames of css (heartbeat, COMMAND_ACK) verify with pymavlink,
  - the signed frames of this ROC are accepted by css (a signed SET_MODE is forwarded, the answer COMMAND_ACK comes back).
Usage: python roc_pymavlink.py <xml folder> <css ip:port> <own ip:port> <key hex> [seconds]
Needs: pip install pymavlink lxml.  Exit code 0 when every check passes.
"""
import os
import socket
import subprocess
import sys
import tempfile
import time

xml_dir, css_addr, own_addr, key_hex = sys.argv[1:5]
run_s = float(sys.argv[5]) if len(sys.argv) > 5 else 14.0
work = tempfile.mkdtemp()
subprocess.run([sys.executable, "-m", "pymavlink.tools.mavgen", "--lang=Python3", "--wire-protocol=2.0", "--output=" + os.path.join(work, "xl300_dialect"),
                os.path.join(xml_dir, "common.xml")], check=True, capture_output=True)
sys.path.insert(0, work)
import xl300_dialect as d  # noqa: E402

host, port = own_addr.split(":")
chost, cport = css_addr.split(":")
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((host, int(port)))
sock.setblocking(False)
peer = (chost, int(cport))


class Sink:
    def write(self, b):
        sock.sendto(b, peer)


key = bytes.fromhex(key_hex)
tx = d.MAVLink(Sink(), srcSystem=67, srcComponent=158)
tx.signing.secret_key = key
tx.signing.sign_outgoing = True
tx.signing.link_id = 1
tx.signing.timestamp = int((time.time() - 1420070400) * 100000)  # 10 us units since 1 Jan 2015
rx = d.MAVLink(None, srcSystem=67, srcComponent=158)
rx.signing.secret_key = key
rx.signing.sign_outgoing = False
rx.signing.allow_unsigned_callback = lambda mav, msgid: False  # unsigned frames are refused: every frame must verify

seen = {"signed_heartbeat": 0, "ack": None, "bad": 0}
t0 = time.time()
sent_cmd = False
last_hb = 0.0
while time.time() - t0 < run_s:
    now = time.time()
    if now - last_hb >= 1.0:
        tx.heartbeat_send(6, 8, 0, 0, 4)
        last_hb = now
    if not sent_cmd and now - t0 > 3:
        tx.command_long_send(1, 1, 176, 0, 3, 0, 0, 0, 0, 0, 0)  # DO_SET_MODE auto, signed
        sent_cmd = True
    try:
        data, _ = sock.recvfrom(2048)
    except BlockingIOError:
        time.sleep(0.02)
        continue
    try:
        for m in rx.parse_buffer(data) or []:
            if m.get_type() == "HEARTBEAT":
                seen["signed_heartbeat"] += 1
            elif m.get_type() == "COMMAND_ACK":
                seen["ack"] = (m.command, m.result)
    except Exception as e:  # a frame whose signature does not verify
        seen["bad"] += 1
        print("frame refused by pymavlink:", e)

ok = seen["signed_heartbeat"] >= 3 and seen["bad"] == 0 and seen["ack"] is not None and seen["ack"][0] == 176
print("signed heartbeats of css verified by pymavlink:", seen["signed_heartbeat"], "| frames refused:", seen["bad"], "| COMMAND_ACK:", seen["ack"])
print("RESULT:", "PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
