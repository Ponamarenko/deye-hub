#pragma once

// Single source of truth for the firmware version.
// Bump this on every release: OTA page, /status and the boot banner read it.
#define DEYE_HUB_VERSION "1.5.51"

// Full git commit SHA of the build, injected by tools/add_build_sha.py.
#ifndef DEYE_BUILD_SHA
#define DEYE_BUILD_SHA "unknown"
#endif
