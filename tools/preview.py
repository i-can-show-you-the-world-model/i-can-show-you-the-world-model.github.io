"""Serve the static draft locally, including video byte ranges."""
import argparse
from functools import partial
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import re
from urllib.error import URLError
from urllib.parse import parse_qs, urlencode, urlsplit
from urllib.request import urlopen


class PreviewHandler(SimpleHTTPRequestHandler):
    def arxiv_lookup(self, query):
        params = parse_qs(query)
        paper_id = params.get("id", [""])[0]
        title = params.get("title", [""])[0].strip()
        if re.fullmatch(r"(?:\d{4}\.\d{4,5}|[a-z.-]+/\d{7})", paper_id, re.I):
            search = {"id_list": paper_id}
        elif title and not paper_id and len(title) <= 350:
            words = re.findall(r"[^\W_]+", title)
            if not words:
                self.send_error(HTTPStatus.BAD_REQUEST)
                return
            phrase = title.replace('"', " ").strip()
            search = {"search_query": f'ti:"{phrase}"'}
        else:
            self.send_error(HTTPStatus.BAD_REQUEST)
            return

        url = "https://export.arxiv.org/api/query?" + urlencode({**search, "max_results": 5})
        feed_type = "application/atom+xml"
        try:
            with urlopen(url, timeout=12) as upstream:
                body = upstream.read(256_000)
        except (URLError, OSError):
            if paper_id:
                fallback = f"https://arxiv.org/abs/{paper_id}"
                feed_type = "text/html"
            else:
                fallback = "https://api.semanticscholar.org/graph/v1/paper/search/match?" + urlencode(
                    {"query": title, "fields": "title,authors,externalIds"}
                )
                feed_type = "application/json"
            try:
                with urlopen(fallback, timeout=8) as upstream:
                    body = upstream.read(256_000)
            except (URLError, OSError):
                self.send_error(HTTPStatus.BAD_GATEWAY, "Paper lookup unavailable")
                return
        self.send_response(HTTPStatus.OK)
        self.send_header("Content-Type", f"{feed_type}; charset=utf-8")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Security-Policy", "default-src 'none'; sandbox")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        request = urlsplit(self.path)
        if request.path == "/api/arxiv":
            return self.arxiv_lookup(request.query)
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
