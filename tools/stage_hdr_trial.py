#!/usr/bin/env python3
"""Stage one audited HDR trial ELF on the PS5; never execute it."""
import argparse
import hashlib
import http.client
import json
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REMOTE_DIR = "/data/lpz"
VARIANTS = {
    "buffer-only": ("gk-lpz-hdr-buffer-only-trial.elf", "gk-lpz-hdr-buffer-only-trial.elf", "a108af11e43d9483f48cab289b00dd0f1911f7f947b63f58d9d5bfac2cb55cfa"),
    "full-v2": ("gk-lpz-hdr-auto-trial-v2.elf", "gk-lpz-hdr-auto-trial-v2.elf", "857fc9e31dce122cc33e5dad1e12da9615c0c5e4eba8f6f653d59a302897e7d8"),
}


def api(base, route, fields=None, *, form=False):
    fields = fields or {}
    if form:
        req = urllib.request.Request(base + route, data=urllib.parse.urlencode(fields).encode(),
                                     headers={"Content-Type": "application/x-www-form-urlencoded"})
    else:
        req = urllib.request.Request(base + route + "?" + urllib.parse.urlencode(fields),
                                     method="GET" if route == "/api/list" else "POST")
    with urllib.request.urlopen(req, timeout=30) as response:
        result = json.load(response)
    if not result.get("ok"):
        raise RuntimeError(f"{route}: {result}")
    return result


def remote_digest(base, path):
    task = api(base, "/api/download/prepare", {"paths": path}, form=True)["task_id"]
    with urllib.request.urlopen(base + "/api/download?" + urllib.parse.urlencode({"id": task}), timeout=60) as response:
        return hashlib.sha256(response.read()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("variant", choices=VARIANTS)
    parser.add_argument("--host", default="192.168.8.210")
    parser.add_argument("--port", type=int, default=8888)
    args = parser.parse_args()
    local_name, name, expected = VARIANTS[args.variant]
    data = (ROOT / "install/trial" / local_name).read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest != expected:
        raise RuntimeError(f"local ELF changed: {digest}")
    base = f"http://{args.host}:{args.port}"
    entries = {e["name"]: e for e in api(base, "/api/list", {"path": REMOTE_DIR})["entries"]}
    if name in entries:
        if remote_digest(base, entries[name]["path"]) != expected:
            raise RuntimeError("remote file with this name differs; refusing overwrite")
        print(f"already staged and verified: {REMOTE_DIR}/{name}")
        return
    task = api(base, "/api/upload/prepare", {
        "path": REMOTE_DIR, "src": name, "total": len(data), "count": 1,
        "rels": name, "sizes": len(data), "overwrite": 0,
    }, form=True)["task_id"]
    try:
        conn = http.client.HTTPConnection(args.host, args.port, timeout=60)
        try:
            conn.putrequest("POST", "/api/upload-file")
            conn.putheader("Content-Type", "application/octet-stream")
            conn.putheader("Content-Length", str(len(data)))
            conn.putheader("X-WFM-Task-ID", str(task))
            conn.putheader("X-WFM-Path", urllib.parse.quote(REMOTE_DIR, safe=""))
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
    actual = remote_digest(base, REMOTE_DIR + "/" + name)
    if actual != expected:
        raise RuntimeError(f"remote hash mismatch: {actual}")
    print(f"staged and verified: {REMOTE_DIR}/{name} sha256={actual}")


if __name__ == "__main__":
    main()
