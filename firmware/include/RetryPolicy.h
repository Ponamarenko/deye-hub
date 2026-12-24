#pragma once

#include <cstdint>

// Result of a single readHoldingRegisters attempt.
enum class ReadResult {
  Ok,            // block read successfully
  Timeout,       // request timed out (any byte count, incl. 0)
  Rejected,      // inverter explicitly rejected (exception code)
  OtherError,    // short frame, bad CRC, wrong slave ID, etc.
};

// Action the caller should take after a failed attempt.
enum class RetryAction {
  Accept,              // result was Ok — nothing to do
  ReconnectAndRetry,   // close socket, wait kReconnectCooldownMs, reconnect, retry once
  GiveUpBlock,         // block unreadable this cycle — move on without more retries
};

// Cooldown after a timeout before reconnecting. 1000 ms lets the logger drop
// the half-open socket and its stale reply queue.
static constexpr uint32_t kReconnectCooldownMs = 1000;

// Decide what to do after a failed attempt.
//   result          — outcome of this attempt
//   attempt         — 0-based index of the attempt just made (0 = first)
//   consecutiveTimeouts — timeouts in a row for this block on this connection
RetryAction decideRetry(ReadResult result, uint8_t attempt, uint8_t consecutiveTimeouts) {
  if (result == ReadResult::Ok) return RetryAction::Accept;
  // Explicit rejection or other protocol error: never retry on same socket.
  if (result != ReadResult::Timeout) return RetryAction::GiveUpBlock;
  // Timeout: only on the first attempt do we reconnect and retry once.
  if (attempt == 0 && consecutiveTimeouts == 1) {
    return RetryAction::ReconnectAndRetry;
  }
  // Any further timeout: give up this block for the cycle.
  return RetryAction::GiveUpBlock;
}
