#!/usr/bin/env python3
"""Upload the two LSFG trial files through PS5 Web File Manager without running them."""
import hashlib
import http.client
from pathlib import Path
import urllib.parse

from stage_hdr_trial import api, remote_digest

ROOT = Path(__file__).resolve().parents[1]
HOST = "192.168.8.210"
PORT = 8888
REMOTE = "/data/lpz"
FILES = (
    (ROOT / "private/lossless.pack", "lossless.pack"),
    (ROOT / "install/trial/gk-lpz-lsfg-v0.7-trial.elf", "gk-lpz-lsfg-v0.7-trial.elf"),
)


def main() -> None:
    base = f"http://{HOST}:{PORT}"
    entries = {e["name"]: e for e in api(base, "/api/list", {"path": REMOTE})["entries"]}
    for source, name in FILES:
        data = source.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        path = f"{REMOTE}/{name}"
        if name in entries:
            existing = remote_digest(base, path)
            if existing != digest:
                raise RuntimeError(f"refusing to replace different remote file: {path}")
            print(f"already staged: {path} sha256={digest}")
            continue
        task = api(base, "/api/upload/prepare", {
            "path": REMOTE, "src": name, "total": len(data), "count": 1,
            "rels": name, "sizes": len(data), "overwrite": 0,
        }, form=True)["task_id"]
        try:
            conn = http.client.HTTPConnection(HOST, PORT, timeout=60)
            try:
                conn.putrequest("POST", "/api/upload-file")
                conn.putheader("Content-Type", "application/octet-stream")
                conn.putheader("Content-Length", str(len(data)))
                conn.putheader("X-WFM-Task-ID", str(task))
                conn.putheader("X-WFM-Path", urllib.parse.quote(REMOTE, safe=""))
                conn.putheader("X-WFM-Rel", urllib.parse.quote(name, safe=""))
                conn.putheader("X-WFM-Size", str(len(data)))
                conn.putheader("X-WFM-Overwrite", "0")
                conn.endheaders()
                conn.send(data)
                response = conn.getresponse()
                body = response.read(1024)
                if response.status != 200:
                    raise RuntimeError(f"upload HTTP {response.status}: {body!r}")
            finally:
                conn.close()
            api(base, "/api/upload/finish", {"task_id": task})
        except Exception:
            try:
                api(base, "/api/cancel", {"id": task})
            except Exception:
                pass
            raise
        actual = remote_digest(base, path)
        if actual != digest:
            raise RuntimeError(f"remote hash mismatch for {path}: {actual}")
        print(f"staged: {path} sha256={digest}")


if __name__ == "__main__":
    main()
