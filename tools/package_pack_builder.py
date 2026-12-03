#!/usr/bin/env python3
"""Create the redistributable local pack builder without including any DLL or shaders."""
from __future__ import annotations

from pathlib import Path
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BUILDER = ROOT / "local-builder"
ZIP = ROOT / "install" / "release" / "gk-lzp-lsfg-dll-converter-v0.9.zip"

LAUNCHER = '''#!/usr/bin/env python3
"""Serve the builder only on this computer and open it in a browser."""
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from functools import partial
import webbrowser

directory = Path(__file__).resolve().parent
handler = partial(SimpleHTTPRequestHandler, directory=str(directory))
server = ThreadingHTTPServer(("127.0.0.1", 0), handler)
url = f"http://127.0.0.1:{server.server_address[1]}/"
print("gk-lzp-lsfg v0.9 DLL converter:", url, flush=True)
print("Select your installed Lossless.dll in the browser. Press Ctrl+C here when done.", flush=True)
webbrowser.open(url)
try:
    server.serve_forever()
except KeyboardInterrupt:
    pass
finally:
    server.server_close()
'''
WINDOWS = '''@echo off
cd /d "%~dp0"
where py >nul 2>&1
if %ERRORLEVEL% EQU 0 goto USE_PY
where python >nul 2>&1
if %ERRORLEVEL% EQU 0 goto USE_PYTHON
echo Python 3 is required. Install it from https://www.python.org/downloads/ and retry.
pause
exit /b 1
:USE_PY
py -3 start-builder.py
exit /b %ERRORLEVEL%
:USE_PYTHON
python start-builder.py
exit /b %ERRORLEVEL%
'''
UNIX = '''#!/usr/bin/env sh
cd "$(dirname "$0")" || exit 1
exec python3 start-builder.py
'''
GUIDE = '''# gk-lzp-lsfg v0.9 DLL converter

This tool extracts 25 LSFG shaders from **your own** Lossless Scaling 3.2.2+
`Lossless.dll`, compiles them for PS5, and downloads `lossless.pack`. No DLL or
Lossless Scaling shader is included in this ZIP. The DLL stays in your browser;
the builder loads the Pyodide runtime from jsDelivr, so an internet connection
is required for first use.

1. Extract this ZIP to a folder. Do not run it from inside the ZIP preview.
2. Windows: double-click `start-builder.bat`. Linux/macOS: run
   `sh start-builder.sh` in a terminal. Python 3 is required.
3. In the browser page that opens, choose your installed `Lossless.dll` from
   `Steam/steamapps/common/Lossless Scaling/`. The builder extracts and compiles
   the shaders automatically; wait for **Done**.
4. Click **Download lossless.pack**. With GTA VI closed, copy that file to
   `/data/lpz/lossless.pack` on the PS5 using Web File Manager or FTP.
5. Cold boot, launch `gk-lzp-lsfg.elf` once, then launch GTA VI.

Do not publish or share your generated pack. The converter is for this release's
no-Guard ABI-2 pack and differs from upstream LPZ's Guard pack builder.
'''


def main() -> None:
    subprocess.run([sys.executable, str(ROOT / "tools" / "prepare_lsfg_builder.py")], check=True)
    ZIP.parent.mkdir(parents=True, exist_ok=True)
    content = {
        "index.html": (BUILDER / "index.html").read_bytes(),
        "lpz_bundle.js": (BUILDER / "lpz_bundle.js").read_bytes(),
        "lpz_psbc.js": (BUILDER / "lpz_psbc.js").read_bytes(),
        "start-builder.py": LAUNCHER.encode(),
        "start-builder.bat": WINDOWS.encode(),
        "start-builder.sh": UNIX.encode(),
        "README.md": GUIDE.encode(),
    }
    with zipfile.ZipFile(ZIP, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as out:
        for name, data in content.items():
            out.writestr(name, data)
    print(f"Pack builder: {ZIP} ({ZIP.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
