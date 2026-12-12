#pragma once

// Optional transports default to enabled to preserve the existing firmware behavior.
#ifndef DEYE_ENABLE_BLE
#define DEYE_ENABLE_BLE 1
#endif
#ifndef DEYE_ENABLE_RS485
#define DEYE_ENABLE_RS485 1
#endif
#ifndef DEYE_MEM_PROBE
#define DEYE_MEM_PROBE 0
#endif
