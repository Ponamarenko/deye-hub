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
assert 'name="full_config"' in portal

# UI wording must describe lock removal, not imply verified inverter writes.
assert 'id="unlockWrites"' in portal
assert 'Снять read_only / local_lock' in portal
assert "Обычное сохранение настроек Portal снова включает read_only." in portal
assert "профиль, WriteGuard, whitelist, диапазоны и readback остаются отдельными блокировками." in portal
assert "Разблокировать запись" not in portal

print("v1.4.29 security/partition source regressions passed.")
