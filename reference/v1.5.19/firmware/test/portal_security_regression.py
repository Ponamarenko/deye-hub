#!/usr/bin/env python3
"""Source-level regression checks for v1.4.29 security and partition fixes."""
from pathlib import Path

FIRMWARE = Path(__file__).resolve().parents[1]
web = (FIRMWARE / "src/web/WebServer.cpp").read_text(encoding="utf-8")
portal = (FIRMWARE / "src/web/PortalPage.h").read_text(encoding="utf-8")

system_start = web.index('server.on("/api/system", HTTP_GET')
system_end = web.index('server.on("/cloud", HTTP_GET', system_start)
system_route = web[system_start:system_end]
assert "esp_partition_iterator_t it=esp_partition_find(" in system_route
assert "const esp_partition_iterator_t originalIterator = it;" in system_route
assert system_route.index("originalIterator = it") < system_route.index("while(it)")
assert system_route.index("while(it)") < system_route.index("esp_partition_iterator_release(originalIterator)")
assert "esp_partition_iterator_release(it)" not in system_route

# This release intentionally retains the existing re-lock policy.
save_start = web.index("void WebServerManager::handleSave")
save_route = web[save_start:]
assert 'newCfg.read_only = server.hasArg("full_config") ? true : server.hasArg("read_only");' in save_route
assert 'if (!server.hasArg("full_config")) newCfg.local_lock = server.hasArg("local_lock");' in save_route

# Constructor step 1: only the System menu (log / QR / service) exists.
html = (FIRMWARE / "data/web/index.html").read_text(encoding="utf-8")
assert html.count("</html>") == 1 and html.rstrip().endswith("</html>")
assert html.index("async function importConfig") < html.rindex("</script>")
for tab in ("link-search", "link-deye", "link-registers", "net-wifi", "net-ap", "net-mqtt", "sys-log", "sys-qr", "sys-service"):
    assert 'id="tab-' + tab + '"' in portal
assert "Разблокировать запись" not in portal
assert 'name="read_only"' not in portal
assert "startDemo" not in portal

print("v1.4.29 security/partition source regressions passed.")
