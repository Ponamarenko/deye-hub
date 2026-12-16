#!/usr/bin/env python3
"""Generate firmware/src/web/PortalPage.h from firmware/data/web/index.html.

The portal page is served from PROGMEM (see WebServerManager::handleRoot),
so the HTML source lives in data/web/index.html and is embedded into the
firmware image by this script. Run after editing the HTML:

    python3 firmware/tools/build_portal.py
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "data" / "web" / "index.html"
DST = ROOT / "src" / "web" / "PortalPage.h"
DELIM = "DEYEPORTAL"

html = SRC.read_text(encoding="utf-8")
if ")%s\"" % DELIM in html or 'R"%s(' % DELIM in html:
    raise SystemExit("portal HTML contains the raw-string delimiter; rename it")

out = (
    "#pragma once\n"
    "#include <Arduino.h>\n\n"
    "// Self-contained LAN portal. Kept in PROGMEM; no LittleFS upload is required.\n"
    "// Source of truth: firmware/data/web/index.html (regenerate with\n"
    "// firmware/tools/build_portal.py).\n"
    'static const char DEYE_HUB_PORTAL_HTML[] PROGMEM = R"' + DELIM + "(\n"
    + html
    + ("" if html.endswith("\n") else "\n")
    + ")" + DELIM + "\";\n"
)
DST.write_text(out, encoding="utf-8")
print("wrote %s (%d bytes of HTML)" % (DST, len(html.encode("utf-8"))))
