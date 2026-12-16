#pragma once

// Canonical text for command parameters.
//
// Both ends must sign the same bytes. JSON key order and number formatting are
// fragile across writers, so the signature covers a sorted key=value list built
// from typed values instead of the raw JSON. Only flat params are allowed.
//
// Arduino-free: used by the firmware and by the host tests.

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

namespace devlink {

constexpr size_t kMaxParams = 8;
constexpr size_t kParamKeyMax = 16;
constexpr size_t kParamValueMax = 24;

class CanonicalParams {
 public:
  void clear() {
    count_ = 0;
    ok_ = true;
  }

  bool ok() const { return ok_; }
  size_t count() const { return count_; }

  bool addInt(const char* key, long long value) {
    char buf[kParamValueMax];
    snprintf(buf, sizeof(buf), "%lld", value);
    return push(key, buf);
  }

  bool addBool(const char* key, bool value) { return push(key, value ? "true" : "false"); }

  // Strings may not contain the separators '&', '=' or the '|' field separator.
  bool addStr(const char* key, const char* value) {
    if (!value) return false;
    if (strchr(value, '&') || strchr(value, '=') || strchr(value, '|')) {
      ok_ = false;
      return false;
    }
    return push(key, value);
  }

  // Renders "a=1&b=true" sorted by key. Returns the length snprintf would need,
  // so a caller can detect a short buffer. Writes at most cap-1 chars.
  size_t render(char* out, size_t cap) const {
    if (!out || cap == 0) return 0;
    CanonicalParams sorted = *this;
    sorted.sort();

    size_t used = 0;
    out[0] = '\0';
    for (size_t i = 0; i < sorted.count_; i++) {
      const size_t need = strlen(sorted.items_[i].key) + 1 + strlen(sorted.items_[i].value) +
                          (i > 0 ? 1 : 0);
      if (used + need >= cap) {
        // Report the full requirement without overrunning the buffer.
        size_t total = need;
        for (size_t j = i; j < sorted.count_; j++) {
          total += strlen(sorted.items_[j].key) + 1 + strlen(sorted.items_[j].value) +
                   (j > 0 ? 1 : 0);
        }
        return used + total;
      }
      if (i > 0) out[used++] = '&';
      const size_t klen = strlen(sorted.items_[i].key);
      memcpy(out + used, sorted.items_[i].key, klen);
      used += klen;
      out[used++] = '=';
      const size_t vlen = strlen(sorted.items_[i].value);
      memcpy(out + used, sorted.items_[i].value, vlen);
      used += vlen;
      out[used] = '\0';
    }
    return used;
  }

  void sort() {
    for (size_t i = 1; i < count_; i++) {
      Param key = items_[i];
      size_t j = i;
      while (j > 0 && strcmp(items_[j - 1].key, key.key) > 0) {
        items_[j] = items_[j - 1];
        j--;
      }
      items_[j] = key;
    }
  }

 private:
  struct Param {
    char key[kParamKeyMax];
    char value[kParamValueMax];
  };

  Param items_[kMaxParams];
  size_t count_ = 0;
  bool ok_ = true;

  bool push(const char* key, const char* value) {
    if (!key || !*key || !value) {
      ok_ = false;
      return false;
    }
    if (strchr(key, '&') || strchr(key, '=') || strchr(key, '|')) {
      ok_ = false;
      return false;
    }
    // Silent truncation would let two different commands sign the same text.
    if (strlen(key) >= kParamKeyMax || strlen(value) >= kParamValueMax ||
        count_ >= kMaxParams) {
      ok_ = false;
      return false;
    }
    strcpy(items_[count_].key, key);
    strcpy(items_[count_].value, value);
    count_++;
    return true;
  }
};

}  // namespace devlink
