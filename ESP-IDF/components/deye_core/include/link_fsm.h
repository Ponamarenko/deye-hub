#pragma once

#include "ilink.h"
#include "retry_policy.h"
#include "types.h"

namespace deye {

// Events that drive the link automaton.
enum class LinkEvent : uint8_t {
  kConnectRequested,  // user/platform wants to connect
  kConnected,         // stream reports connected
  kConnectFailed,     // stream connect failed
  kRequestSent,       // a request was sent successfully
  kRequestOk,         // reply received and valid
  kRequestStale,      // reply carried unexpected seq
  kRequestTimeout,    // no reply before deadline
  kRequestCrcError,   // bad CRC
  kQuietDone,         // quiet window finished
  kCloseRequested,    // platform wants to close
};

// States of the link automaton.
// DISCONNECTED -> CONNECTING -> QUIET -> ONLINE -> DEGRADED -> COOLDOWN ->
//   RECONNECT -> (back to CONNECTING or DISCONNECTED)
enum class LinkState : uint8_t {
  kDisconnected,
  kConnecting,
  kQuiet,          // connected but draining stale input before first request
  kOnline,
  kDegraded,       // link up but recent timeouts; serving from cache
  kCooldown,       // waiting for reconnect cooldown
  kReconnect,      // actively reconnecting
};

// Reason for a state transition (logged).
struct Transition {
  LinkState from;
  LinkState to;
  const char* reason;
  ClockMs now_ms;
};

class LinkFsm {
public:
  // Quiet window after connect: read and discard up to this many bytes / ms.
  static constexpr size_t kQuietMaxBytes = 2048;
  static constexpr ClockMs kQuietMaxMs = 300;

  LinkFsm() = default;

  LinkState state() const { return state_; }

  // Apply an event and return the transition (caller logs it).
  Transition on_event(LinkEvent event, ClockMs now_ms);

  // The last transition (for inspection).
  const Transition& last_transition() const { return last_transition_; }

  // Whether the link is in a state where requests can be sent.
  bool can_request() const { return state_ == LinkState::kOnline; }

private:
  LinkState state_ = LinkState::kDisconnected;
  Transition last_transition_{LinkState::kDisconnected, LinkState::kDisconnected,
                              "init", 0};
};

}  // namespace deye
