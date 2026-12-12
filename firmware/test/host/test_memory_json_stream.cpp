#include <assert.h>
#include <stdint.h>
#include <string>
#include "../../src/web/MemoryJsonStream.h"

int main() {
  std::string live;
  memory_json_stream::live(1250, "{\"pv\":10}", "{\"pv_w\":10}",
    [&live](const char* part) { live += part; });
  assert(live == "{\"age_ms\":1250,\"stale\":false,\"telemetry\":{\"pv\":10},\"fields\":{\"pv_w\":10}}");

  std::string stale;
  memory_json_stream::live(UINT32_MAX, "", "{}",
    [&stale](const char* part) { stale += part; });
  assert(stale == "{\"age_ms\":-1,\"stale\":true,\"telemetry\":null,\"fields\":{}}");

  std::string settings;
  memory_json_stream::settings(4200, true, true, false, "{\"soc\":99}",
    [&settings](const char* part) { settings += part; });
  assert(settings == "{\"available\":true,\"age_sec\":4,\"read_only\":true,\"local_lock\":false,\"writes_enabled\":false,\"settings\":{\"soc\":99}}");
  return 0;
}
