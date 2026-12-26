#include "link_fsm.h"

namespace deye {
Transition LinkFsm::on_event(LinkEvent event, ClockMs now_ms) {
  const LinkState from = state_;
  LinkState to = from;
  const char* reason = "";

  switch (state_) {
    case LinkState::kDisconnected:
      if (event == LinkEvent::kConnectRequested) {
        to = LinkState::kConnecting;
        reason = "connect requested";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "already disconnected";
      }
      break;

    case LinkState::kConnecting:
      if (event == LinkEvent::kConnected) {
        to = LinkState::kQuiet;
        reason = "connected, entering quiet window";
      } else if (event == LinkEvent::kConnectFailed) {
        to = LinkState::kCooldown;
        reason = "connect failed, cooldown";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "close requested while connecting";
      }
      break;

    case LinkState::kQuiet:
      if (event == LinkEvent::kQuietDone) {
        to = LinkState::kOnline;
        reason = "quiet window done";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "close requested in quiet";
      }
      break;

    case LinkState::kOnline:
      if (event == LinkEvent::kRequestOk) {
        to = LinkState::kOnline;
        reason = "request ok";
      } else if (event == LinkEvent::kRequestStale) {
        to = LinkState::kDegraded;
        reason = "stale reply";
      } else if (event == LinkEvent::kRequestTimeout ||
                 event == LinkEvent::kRequestCrcError) {
        to = LinkState::kCooldown;
        reason = "request failed, cooldown";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "close requested";
      }
      break;

    case LinkState::kDegraded:
      if (event == LinkEvent::kRequestOk) {
        to = LinkState::kOnline;
        reason = "recovered";
      } else if (event == LinkEvent::kRequestTimeout ||
                 event == LinkEvent::kRequestCrcError) {
        to = LinkState::kCooldown;
        reason = "degraded request failed, cooldown";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "close requested";
      }
      break;

    case LinkState::kCooldown:
      if (event == LinkEvent::kConnectRequested) {
        to = LinkState::kReconnect;
        reason = "cooldown done, reconnecting";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "close requested in cooldown";
      }
      break;

    case LinkState::kReconnect:
      if (event == LinkEvent::kConnected) {
        to = LinkState::kQuiet;
        reason = "reconnected, entering quiet window";
      } else if (event == LinkEvent::kConnectFailed) {
        to = LinkState::kCooldown;
        reason = "reconnect failed, cooldown";
      } else if (event == LinkEvent::kCloseRequested) {
        to = LinkState::kDisconnected;
        reason = "close requested while reconnecting";
      }
      break;
  }

  last_transition_ = {from, to, reason, now_ms};
  state_ = to;
  return last_transition_;
}

}  // namespace deye
