#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A built site (or build/emu) over HTTPS on this Mac's network address, for a phone on the same Wi-Fi.

    python3 tools/serve_https.py DIR [PORT] [--host ADDRESS]

    DIR    build/site (tools/make_site.py) or build/emu (web/emu/build.sh); the emulator is at /emu/ or at /
    PORT   default 8443
    --host the address to listen on; default this Mac's own on the network (what a phone can reach)

The game's sound runs in an AudioWorklet, which a browser gives only to a secure page: plain http from another
machine is not one (http://localhost is, but a phone cannot reach the Mac's localhost). So this makes its own
certificate with openssl (self-signed, for this address, kept in build/https/ and made again when the address
changes) and serves over HTTPS. The phone warns once that the certificate is nobody's it knows; accept it:
  Android Chrome: "Your connection is not private": ADVANCED, then PROCEED TO <address> (UNSAFE)
  iPhone Safari:  "This Connection Is Not Private": SHOW DETAILS, then VISIT THIS WEBSITE, VISIT WEBSITE
A self-signed page cannot be installed as an app by Chrome (it wants a certificate it trusts); ADD TO HOME SCREEN
on an iPhone works. Ctrl-C stops it.
"""
import argparse
import functools
import http.server
import os
import socket
import ssl
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CERTS = ROOT / "build" / "https"
TYPES = {".wasm": "application/wasm", ".webmanifest": "application/manifest+json", ".js": "text/javascript",
         ".mjs": "text/javascript", ".css": "text/css", ".png": "image/png", ".gif": "image/gif", ".svg": "image/svg+xml"}


def lan_address():
    """This Mac's address on the network: the one a packet to the outside would leave from (nothing is sent)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("10.255.255.255", 1))
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()


def certificate(host):
    """A self-signed certificate for host (and localhost), made once per address."""
    CERTS.mkdir(parents=True, exist_ok=True)
    key, crt, made = CERTS / "key.pem", CERTS / "cert.pem", CERTS / "for.txt"
    if key.exists() and crt.exists() and made.exists() and made.read_text() == host:
        return crt, key
    san = f"IP:{host},DNS:localhost,IP:127.0.0.1" if host.replace(".", "").isdigit() else f"DNS:{host},DNS:localhost,IP:127.0.0.1"
    cfg = CERTS / "openssl.cnf"
    cfg.write_text("[req]\ndistinguished_name=dn\nx509_extensions=ext\nprompt=no\n[dn]\nCN=FM-ARCAVE " + host + "\n"
                   "[ext]\nsubjectAltName=" + san + "\nbasicConstraints=critical,CA:FALSE\n"
                   "keyUsage=critical,digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth\n")
    # (825 days: the longest an Apple device accepts for a server certificate)
    subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-sha256", "-days", "825",
                    "-keyout", str(key), "-out", str(crt), "-config", str(cfg)], check=True, capture_output=True)
    made.write_text(host)
    return crt, key


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, **TYPES}

    def translate_path(self, path):
        p = super().translate_path(path)
        # build/emu alone: the page asks for ../site.css, which only the whole site has; the repo's own stands in
        if not os.path.exists(p) and path.split("?")[0].endswith("/site.css"):
            return str(ROOT / "web" / "site" / "site.css")
        return p

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")   # (a phone keeps no stale copy of the game between builds)
        super().end_headers()

    def log_message(self, fmt, *args):
        if os.environ.get("SERVE_LOG"):
            super().log_message(fmt, *args)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("dir")
    ap.add_argument("port", nargs="?", type=int, default=8443)
    ap.add_argument("--host", default=None)
    a = ap.parse_args()
    d = Path(a.dir).resolve()
    if not (d / "index.html").exists() and not (d / "emu" / "index.html").exists():
        sys.exit(f"serve_https: {d} has no index.html (build it first: web/emu/build.sh, tools/make_site.py)")
    host = a.host or lan_address()
    crt, key = certificate(host)
    httpd = http.server.ThreadingHTTPServer((host, a.port), functools.partial(Handler, directory=str(d)))
    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.load_cert_chain(crt, key)
    httpd.socket = tls.wrap_socket(httpd.socket, server_side=True)
    page = "/emu/" if (d / "emu" / "index.html").exists() else "/"
    print(f"serving {d} over HTTPS", flush=True)
    where = "on this computer" if host.startswith("127.") or host == "localhost" else "on a phone on the same Wi-Fi"
    print(f"open {where}:  https://{host}:{httpd.server_address[1]}{page}", flush=True)
    print("the phone warns that the certificate is not trusted (it is this Mac's own): accept it once.", flush=True)
    print("  Android Chrome: ADVANCED, then PROCEED.   iPhone Safari: SHOW DETAILS, then VISIT THIS WEBSITE.", flush=True)
    print("Ctrl-C stops it.", flush=True)
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
