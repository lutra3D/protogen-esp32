#!/usr/bin/env python3
"""Serve Protogen Screen Sharing on this computer and open it in a browser."""

import argparse
import errno
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import shutil
import subprocess
import sys
from threading import Thread
import webbrowser


class AppHandler(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map, ".js": "text/javascript"}

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, message_format, *args):
        if self.command not in ("GET", "HEAD"):
            super().log_message(message_format, *args)


def browser_paths():
    if sys.platform == "win32":
        for browser in ("Google/Chrome/Application/chrome.exe", "Microsoft/Edge/Application/msedge.exe"):
            for variable in ("PROGRAMFILES", "PROGRAMFILES(X86)", "LOCALAPPDATA"):
                base = os.environ.get(variable)
                if base:
                    yield Path(base) / browser
    elif sys.platform == "darwin":
        for name in ("Google Chrome", "Microsoft Edge"):
            for base in (Path("/Applications"), Path.home() / "Applications"):
                yield base / (name + ".app") / "Contents" / "MacOS" / name
    for name in ("google-chrome", "google-chrome-stable", "microsoft-edge", "microsoft-edge-stable", "chromium", "chromium-browser"):
        executable = shutil.which(name)
        if executable:
            yield Path(executable)


def open_app(url):
    for executable in browser_paths():
        if executable.is_file():
            try:
                subprocess.Popen([str(executable), url], stdin=subprocess.DEVNULL,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                 start_new_session=True)
            except OSError:
                continue
            return
    if not webbrowser.open(url):
        print("Open the address above in desktop Chrome or Edge.", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765, help="Local port (default: 8765, 0 to pick a free port)")
    parser.add_argument("--no-browser", action="store_true", help="Print the address without opening the browser")
    args = parser.parse_args()
    if not 0 <= args.port <= 65535:
        parser.error("--port must be between 0 and 65535")

    # Python 3.8's HTTP handler expects a string when translating directory URLs.
    web_root = Path(__file__).resolve().parent / "web"
    handler = partial(AppHandler, directory=str(web_root))
    try:
        server = ThreadingHTTPServer(("127.0.0.1", args.port), handler)
    except OSError as error:
        if error.errno not in (errno.EADDRINUSE, 10048):
            raise
        server = ThreadingHTTPServer(("127.0.0.1", 0), handler)

    with server:
        url = f"http://127.0.0.1:{server.server_port}/"
        print(f"Protogen Screen Sharing is running at {url}", flush=True)
        print("Keep this window open while sharing. Press Ctrl+C to stop.", flush=True)
        if not args.no_browser:
            Thread(target=open_app, args=(url,), daemon=True).start()
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
