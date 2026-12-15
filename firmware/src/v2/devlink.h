#pragma once
#include <Arduino.h>

// GyverHub devLink(): the exact query string the web/app uses to add a device
// by id/prefix/ip/http_port. No broker credentials are included.
String devLink();
