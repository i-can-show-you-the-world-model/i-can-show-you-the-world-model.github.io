"""Serve the static draft locally, including video byte ranges."""
import argparse
from functools import partial
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import re


class PreviewHandler(SimpleHTTPRequestHandler):
    def do_GET(self):
        path = Path(self.translate_path(self.path))
        header = self.headers.get("Range")
        if not header or path.suffix != ".mp4" or not path.is_file():
            return super().do_GET()

        match = re.fullmatch(r"bytes=(\d*)-(\d*)", header)
        with path.open("rb") as media:
            size = path.stat().st_size
            if not match or not any(match.groups()):
                return self.unsatisfied_range(size)
            first, last = match.groups()
            if first:
                start = int(first)
                end = min(int(last), size - 1) if last else size - 1
            else:
                start, end = max(0, size - int(last)), size - 1
            if start > end:
                return self.unsatisfied_range(size)

            length = end - start + 1
            self.send_response(HTTPStatus.PARTIAL_CONTENT)
            self.send_header("Content-Type", "video/mp4")
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Content-Range", f"bytes {start}-{end}/{size}")
            self.send_header("Content-Length", str(length))
            self.end_headers()
            media.seek(start)
            self.wfile.write(media.read(length))

    def unsatisfied_range(self, size):
        self.send_response(HTTPStatus.REQUESTED_RANGE_NOT_SATISFIABLE)
        self.send_header("Content-Range", f"bytes */{size}")
        self.send_header("Content-Length", "0")
        self.end_headers()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8000)
    port = parser.parse_args().port
    serve = partial(PreviewHandler, directory=Path(__file__).resolve().parents[1])
    with ThreadingHTTPServer(("127.0.0.1", port), serve) as server:
        print(f"Workshop preview at http://127.0.0.1:{port}", flush=True)
        server.serve_forever()
