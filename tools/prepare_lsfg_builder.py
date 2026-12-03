#!/usr/bin/env python3
"""Prepare the local, no-Guard ABI-2 DLL converter for gk-lzp-lsfg v0.9.

The player's Lossless.dll is selected in the browser and never copied here.
"""
from __future__ import annotations

import base64
import hashlib
import io
from pathlib import Path
import re
import subprocess
from urllib.request import urlopen
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "local-builder"
COMMIT = "fe2793c0b7d34896bb8c8cf8132c003f6effcce5"
FILES = {
    "builder/index.html": "34ce895d44bb4059a356d8bde9e08cef39fb2a9330b9a6c9179c130f43bb9cc9",
    "builder/lpz_bundle.js": "fb9174915a2e3af0502dd31e4bf6dabc0931bd1ab9801b077e524c3b9422ff2e",
    "builder/lpz_psbc.js": "9176c0a9f228d6ce3b000d90484dffaf43072b3675a2104ceed601485b16b7c5",
}


def upstream(path: str, expected: str) -> bytes:
    cp = subprocess.run(
        ["git", "show", f"{COMMIT}:{path}"], cwd=ROOT, capture_output=True
    )
    if cp.returncode == 0:
        data = cp.stdout
    else:
        url = f"https://raw.githubusercontent.com/Lilpez/LPZ-Framegen/{COMMIT}/{path}"
        with urlopen(url, timeout=30) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"upstream builder hash mismatch: {path}")
    return data


def main() -> None:
    OUT.mkdir(exist_ok=True)
    files = {path: upstream(path, sha) for path, sha in FILES.items()}
    js = files["builder/lpz_bundle.js"].decode("ascii")
    match = re.search(r'(LPZ_BUNDLE_B64\s*=\s*")([^"]+)(")', js)
    if not match:
        raise ValueError("upstream builder bundle changed")
    original = zipfile.ZipFile(io.BytesIO(base64.b64decode(match.group(2))))
    packed = io.BytesIO()
    with zipfile.ZipFile(packed, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as dst:
        for name in original.namelist():
            dst.writestr(name, original.read(name))
        for ext in ("bin", "cache", "txt"):
            name = f"mihawk/menu.{ext}"
            dst.writestr(name, (ROOT / "source" / name).read_bytes())
    patched = packed.getvalue()
    js = js[: match.start(2)] + base64.b64encode(patched).decode("ascii") + js[match.end(2) :]
    js = js.replace('6f47c38605cc', hashlib.sha256(patched).hexdigest()[:12])
    html = files["builder/index.html"].decode("utf-8")
    if "LSFG_GUARD='1'" not in html:
        raise ValueError("upstream Guard selection changed")
    html = html.replace("LSFG_GUARD='1'", "LSFG_GUARD='0'")
    html = html.replace("Lossless + Guard", "Lossless without Guard")
    html = html.replace('src="lpz_bundle.js"', 'src="lpz_bundle.js?v=lsfg"')
    replacements = {
        "<title>LPZ Lossless Builder</title>": "<title>gk-lzp-lsfg v0.9 DLL converter</title>",
        "<h1><b>LPZ</b> Lossless Builder</h1>": "<h1><b>gk-lzp-lsfg</b> pack builder</h1>",
        "Turns your own Lossless Scaling into a pack that LPZ Framegen can load on the PS5.":
            "Extracts and compiles shaders from your own Lossless Scaling DLL for gk-lzp-lsfg v0.9 on PS5.",
        "The result is one small file, <code>lossless.pack</code>, made only for your console. Do not share it.":
            "The result is <code>lossless.pack</code>. Keep it private; do not upload or share it.",
        "With the game closed, send the file by FTP to <code>/data/lpz/lossless.pack</code>.":
            "With GTA VI closed, copy the downloaded pack to <code>/data/lpz/lossless.pack</code> using PS5 Web File Manager or FTP.",
        "Start the game. In the LPZ menu, <b>Generator</b> can now be switched to <b>Lossless</b>.":
            "After a cold boot, launch <code>gk-lzp-lsfg.elf</code> once through Payload Manager or Web File Manager, then start GTA VI. LSFG is selected automatically; there is no menu.",
        "If Lossless stays grey, the pack is missing, damaged, or made for another LPZ version: build it again with the builder that came with your LPZ.":
            "If the payload reports a missing or invalid pack, check the exact path and rebuild with this v0.9 converter.",
        "Part of LPZ Framegen (GPL-3.0). Uses opengnm-psbc and Mesa (MIT) compiled to WebAssembly, and Pyodide (MPL-2.0). Lossless Scaling is a product of THS; nothing of it is included in this page.":
            "Derived from the LPZ Framegen builder (GPL-3.0). Uses opengnm-psbc and Mesa (MIT) compiled to WebAssembly, and Pyodide (MPL-2.0). Lossless Scaling is a product of THS; its DLL and shaders are not included in this builder.",
    }
    for old, new in replacements.items():
        if html.count(old) != 1:
            raise ValueError(f"upstream builder text changed: {old[:40]}")
        html = html.replace(old, new)
    (OUT / "index.html").write_text(html)
    (OUT / "lpz_bundle.js").write_text(js)
    (OUT / "lpz_psbc.js").write_bytes(files["builder/lpz_psbc.js"])
    print(f"Local builder ready: {OUT / 'index.html'}")
    print("Run: python3 -m http.server 8765 --bind 127.0.0.1 --directory local-builder")


if __name__ == "__main__":
    main()
