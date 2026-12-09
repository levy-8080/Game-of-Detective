#!/usr/bin/env python3
"""DEAD AIR — Localhost Release Server (Python standard library only).

Serves the local web/ directory on 127.0.0.1 with strict application/wasm MIME
type support so the C++17 WebAssembly game runs locally in Chrome without any
cloud hosting, Node.js, or external dependencies.

Usage:
    python3 tools/serve_local.py
    python3 tools/serve_local.py --port 8080
"""

from __future__ import annotations

import argparse
import http.server
import mimetypes
import os
import signal
import socketserver
import sys
from pathlib import Path


DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 8000


class DeadAirHTTPHandler(http.server.SimpleHTTPRequestHandler):
    """Static handler enforcing exact MIME types for WebAssembly & ES modules."""

    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "application/javascript; charset=utf-8",
        ".mjs": "application/javascript; charset=utf-8",
        ".css": "text/css; charset=utf-8",
        ".html": "text/html; charset=utf-8",
        ".json": "application/json; charset=utf-8",
        ".svg": "image/svg+xml",
        ".jpg": "image/jpeg",
        ".jpeg": "image/jpeg",
        ".png": "image/png",
        ".webp": "image/webp",
    }

    def end_headers(self) -> None:
        # Ensure local edits and WASM rebuilds reload cleanly in Chrome.
        self.send_header("Cache-Control", "no-cache")
        self.send_header("X-Content-Type-Options", "nosniff")
        super().end_headers()

    def send_error(self, code: int, message: str | None = None, explain: str | None = None) -> None:
        if code == 404:
            body = (
                "<!DOCTYPE html><html lang='en'><head><meta charset='UTF-8'>"
                "<title>404 — DEAD AIR Local Server</title>"
                "<style>body{background:#070708;color:#e8e0d2;font-family:system-ui,sans-serif;"
                "display:flex;align-items:center;justify-content:center;min-height:100vh;margin:0}"
                "main{max-width:480px;padding:2rem;border:1px solid rgba(212,198,174,.24);background:#121214}"
                "a{color:#c49a5c}</style></head><body><main>"
                "<h1>404 — Signal Lost</h1>"
                "<p>The requested local file was not found in <code>web/</code>.</p>"
                "<p><a href='/'>Return to DEAD AIR</a></p></main></body></html>"
            ).encode("utf-8")
            self.send_response(404)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            if self.command != "HEAD":
                self.wfile.write(body)
            return
        super().send_error(code, message, explain)


class ReusableThreadingHTTPServer(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def resolve_web_dir(custom_dir: str | None) -> Path:
    if custom_dir:
        return Path(custom_dir).resolve()
    repo_root = Path(__file__).resolve().parent.parent
    return (repo_root / "web").resolve()


def validate_web_assets(web_dir: Path) -> list[str]:
    missing: list[str] = []
    required = [
        "index.html",
        "engine/deadair.js",
        "engine/deadair.wasm",
    ]
    for rel in required:
        target = web_dir / rel
        if not target.is_file() or target.stat().st_size == 0:
            missing.append(rel)
    return missing


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Serve DEAD AIR locally over HTTP on 127.0.0.1 (Python stdlib only)."
    )
    parser.add_argument(
        "--host",
        default=DEFAULT_HOST,
        help=f"Bind address (default: {DEFAULT_HOST}; kept localhost-only by default).",
    )
    parser.add_argument(
        "--port",
        type=int,
        default=DEFAULT_PORT,
        help=f"TCP port to listen on (default: {DEFAULT_PORT}).",
    )
    parser.add_argument(
        "--directory",
        default=None,
        help="Optional override for the web/ directory path.",
    )
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv if argv is not None else sys.argv[1:])

    if args.port < 1 or args.port > 65535:
        print(f"Error: port must be between 1 and 65535 (got {args.port}).", file=sys.stderr)
        return 2

    web_dir = resolve_web_dir(args.directory)
    if not web_dir.is_dir():
        print(f"Error: web directory not found at '{web_dir}'.", file=sys.stderr)
        return 1

    missing = validate_web_assets(web_dir)
    if missing:
        print("Error: required production files are missing from web/:", file=sys.stderr)
        for item in missing:
            print(f"  - {web_dir / item}", file=sys.stderr)
        print(
            "Build the WebAssembly engine first (e.g. `emcmake cmake --preset wasm-release && "
            "cmake --build --preset wasm-release`).",
            file=sys.stderr,
        )
        return 1

    mimetypes.add_type("application/wasm", ".wasm")

    def handler_factory(*h_args, **h_kwargs):
        return DeadAirHTTPHandler(*h_args, directory=str(web_dir), **h_kwargs)

    try:
        server = ReusableThreadingHTTPServer((args.host, args.port), handler_factory)
    except OSError as exc:
        print(
            f"Error: could not bind to http://{args.host}:{args.port}/ ({exc}).\n"
            f"Try another port, e.g.: python3 tools/serve_local.py --port {args.port + 1}",
            file=sys.stderr,
        )
        return 1

    actual_port = server.server_address[1]
    base_url = f"http://{args.host}:{actual_port}/"

    def handle_sigterm(_signum, _frame):
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, handle_sigterm)

    print("==========================================")
    print("  DEAD AIR — Local Chrome Release Server")
    print("==========================================")
    print(f"  Serving directory : {web_dir}")
    print(f"  Play DEAD AIR     : {base_url}")
    print(f"  Dev diagnostics   : {base_url}dev-smoke.html")
    print("  Press Ctrl+C to stop cleanly.")
    print("==========================================", flush=True)

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down DEAD AIR local server cleanly.")
    finally:
        server.server_close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
