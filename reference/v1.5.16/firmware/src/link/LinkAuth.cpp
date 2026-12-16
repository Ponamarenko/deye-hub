#include "LinkAuth.h"

namespace devlink {

namespace {

bool addValue(CanonicalParams& p, const char* key, JsonVariantConst v) {
  if (v.is<bool>()) return p.addBool(key, v.as<bool>());
  if (v.is<int>() || v.is<long>() || v.is<long long>()) {
    return p.addInt(key, v.as<long long>());
  }
  if (v.is<unsigned int>() || v.is<unsigned long>() || v.is<unsigned long long>()) {
    return p.addInt(key, (long long)v.as<unsigned long long>());
  }
  if (v.is<const char*>()) return p.addStr(key, v.as<const char*>());
  // Floats, objects and arrays are not part of the command contract; refuse
  // instead of guessing a text form that the server may not produce.
  return false;
}

}  // namespace

size_t buildCanonical(const char* deviceId, const char* cmdId, uint32_t ts,
                      const char* command, JsonObjectConst params, char* out, size_t cap) {
  if (!deviceId || !cmdId || !command || !out || cap == 0) return 0;

  CanonicalParams p;
  p.clear();
  for (JsonPairConst kv : params) {
    if (!addValue(p, kv.key().c_str(), kv.value())) return 0;
  }
  if (!p.ok()) return 0;

  char paramsText[192];
  const size_t paramsNeed = p.render(paramsText, sizeof(paramsText));
  if (paramsNeed >= sizeof(paramsText)) return 0;

  const int need = snprintf(out, cap, "v1|%s|%s|%lu|%s|%s", deviceId, cmdId,
                            (unsigned long)ts, command, paramsText);
  if (need < 0) return 0;
  return (size_t)need;
}

Verdict checkCommand(CommandGate& gate, const char* deviceId, const JsonDocument& doc,
                     const char* cmdId, const char* command, uint32_t nowUnix, uint32_t nowMs) {
  const uint32_t ts = doc["ts"] | (uint32_t)0;
  const char* sig = doc["sig"] | "";
  JsonObjectConst params = doc["params"].as<JsonObjectConst>();

  char canonical[256];
  const size_t need = buildCanonical(deviceId, cmdId, ts, command, params, canonical,
                                     sizeof(canonical));
  if (need == 0 || need >= sizeof(canonical)) {
    // The gate reports MissingSignature before this matters, but a required
    // signature with an unbuildable text must never pass.
    if (gate.signatureRequired()) return Verdict::BadSignature;
    canonical[0] = '\0';
  }

  return gate.authorize(cmdId, ts, canonical, sig, nowUnix, nowMs);
}

void logCanonical(const char* deviceId, const char* cmdId, uint32_t ts,
                  const char* command, JsonObjectConst params) {
  char canonical[256];
  const size_t need = buildCanonical(deviceId, cmdId, ts, command, params, canonical,
                                     sizeof(canonical));
  if (need == 0 || need >= sizeof(canonical)) {
    Serial.println("Link: canonical text is not buildable for this command");
    return;
  }
  Serial.printf("Link: sign this text: %s\n", canonical);
}

}  // namespace devlink
