#!/usr/bin/env python3
"""
Smart Altar Light - Local PWA Server & ESP RainMaker Reverse Proxy
Run: python altar_webapp/server.py
"""

import http.server
import os
import socket
import ssl
import sys
import urllib.error
import urllib.request
from pathlib import Path

PORT = int(os.environ.get("PORT", "8080"))
WEB_ROOT = Path(__file__).resolve().parent
RMAKER_BASE = "https://api.rainmaker.espressif.com"


def get_lan_ip() -> str:
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))
            return s.getsockname()[0]
    except Exception:
        return "127.0.0.1"


class AltarAppHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(WEB_ROOT), **kwargs)

    def end_headers(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type, Authorization")
        self.send_header("Cache-Control", "no-cache")
        super().end_headers()

    def do_OPTIONS(self):
        self.send_response(204)
        self.end_headers()

    def _proxy_rainmaker(self):
        target_path = self.path[len("/rmaker"):]
        if not target_path.startswith("/"):
            target_path = "/" + target_path
        target_url = RMAKER_BASE + target_path

        content_len = int(self.headers.get("Content-Length", "0"))
        body = self.rfile.read(content_len) if content_len > 0 else None

        headers = {"Accept": "application/json"}
        if self.headers.get("Content-Type"):
            headers["Content-Type"] = self.headers["Content-Type"]
        if self.headers.get("Authorization"):
            headers["Authorization"] = self.headers["Authorization"]

        req = urllib.request.Request(target_url, data=body, headers=headers, method=self.command)
        ctx = ssl.create_default_context()

        try:
            with urllib.request.urlopen(req, context=ctx, timeout=20) as resp:
                resp_body = resp.read()
                self.send_response(resp.status)
                self.send_header("Content-Type", resp.headers.get("Content-Type", "application/json"))
                self.send_header("Content-Length", str(len(resp_body)))
                self.end_headers()
                self.wfile.write(resp_body)
        except urllib.error.HTTPError as e:
            err_body = e.read()
            self.send_response(e.code)
            self.send_header("Content-Type", e.headers.get("Content-Type", "application/json"))
            self.send_header("Content-Length", str(len(err_body)))
            self.end_headers()
            self.wfile.write(err_body)
        except Exception as e:
            msg = f'{{"status":"failure","description":"Proxy error: {str(e)}"}}'.encode("utf-8")
            self.send_response(502)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(msg)))
            self.end_headers()
            self.wfile.write(msg)

    def do_GET(self):
        if self.path.startswith("/rmaker/"):
            return self._proxy_rainmaker()
        return super().do_GET()

    def do_POST(self):
        if self.path.startswith("/rmaker/"):
            return self._proxy_rainmaker()
        self.send_error(405, "Method Not Allowed")

    def do_PUT(self):
        if self.path.startswith("/rmaker/"):
            return self._proxy_rainmaker()
        self.send_error(405, "Method Not Allowed")

    def do_DELETE(self):
        if self.path.startswith("/rmaker/"):
            return self._proxy_rainmaker()
        self.send_error(405, "Method Not Allowed")


def main():
    lan_ip = get_lan_ip()
    local_url = f"http://localhost:{PORT}"
    iphone_url = f"http://{lan_ip}:{PORT}"

    print("=" * 64)
    print("  SMART ALTAR LIGHT - REACT PWA WEB APP SERVER")
    print("=" * 64)
    print(f"  [May tinh]  Mo trinh duyet tai : {local_url}")
    print(f"  [iPhone/DT] Cung mang Wi-Fi mo : {iphone_url}")
    print("-" * 64)
    print("  Meo tren iPhone (Safari):")
    print("  1. Mo link tren Safari -> Bam nut Chia se (Share)")
    print("  2. Chon 'Them vao MH chinh' (Add to Home Screen)")
    print("  -> App se hien icon Hoa Sen ngoai man hinh chinh nhu App that!")
    print("=" * 64)

    server = http.server.ThreadingHTTPServer(("0.0.0.0", PORT), AltarAppHandler)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nDa dung server.")
        sys.exit(0)


if __name__ == "__main__":
    main()
