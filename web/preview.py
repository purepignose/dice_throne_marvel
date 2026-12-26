"""Start a loopback-only preview. Requires Python 3.9+ and a compiled dist directory."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import webbrowser

class PreviewServer(ThreadingHTTPServer):
    request_queue_size = 128

class Site(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm",
                      ".js": "text/javascript", ".webp": "image/webp"}

if __name__ == "__main__":
    site = Path(__file__).resolve().parent / "dist"
    if not (site/"game.wasm").is_file():
        raise SystemExit("Missing game.wasm. Build the site first.")
    with PreviewServer(("127.0.0.1", 0), partial(Site, directory=str(site))) as http:
        url = f"http://127.0.0.1:{http.server_port}/"
        print(url, "Press Ctrl+C to stop.", flush=True)
        webbrowser.open(url)
        try:
            http.serve_forever()
        except KeyboardInterrupt:
            pass
