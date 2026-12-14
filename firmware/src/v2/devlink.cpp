#include "devlink.h"
#include "settings_v2.h"
#include <GyverHub.h>
#include <WiFi.h>

extern GyverHub hub;
extern SettingsV2 settings;

String devLink() {
  // Format used by GyverHub-web: origin/path?id=...&prefix=...&ip=...&http_port=...
  // The client supplies its own origin/path; the device only needs the params.
  String out = "?id=";
  out += String(hub.id ? hub.id : "");
  out += "&prefix=";
  out += settings.hubPrefix;
  if (WiFi.isConnected()) {
    out += "&ip=";
    out += WiFi.localIP().toString();
  }
  out += "&http_port=80";
  return out;
}
