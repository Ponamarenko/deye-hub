// Real SolarmanV5Transport sequence validation tests against a scripted fake logger.
#include "Arduino.h"
#include "WiFi.h"
#include "esp_task_wdt.h"
#define private public
#include "../../src/transport/SolarmanV5Transport.cpp"
#undef private
#include <cassert>
#include <iostream>
#include <vector>

static const uint32_t kSn = 3576343262u;
static const std::vector<uint16_t> kGood = {0x1111, 0x2222};
static const std::vector<uint16_t> kOld = {0xDEAD, 0xBEEF};

static std::vector<uint8_t> modbusReply(const std::vector<uint16_t>& regs) {
  std::vector<uint8_t> f{1, 3, static_cast<uint8_t>(regs.size() * 2)};
  for (uint16_t r : regs) {
    f.push_back(static_cast<uint8_t>(r >> 8));
    f.push_back(static_cast<uint8_t>(r & 0xFF));
  }
  const uint16_t crc = solarman::modbusCrc16(f.data(), f.size());
  f.push_back(static_cast<uint8_t>(crc & 0xFF));
  f.push_back(static_cast<uint8_t>(crc >> 8));
  return f;
}

static std::vector<uint8_t> v5Reply(uint16_t seq, uint32_t sn, const std::vector<uint16_t>& regs) {
  std::vector<uint8_t> payload{0x02, 0x01};
  payload.insert(payload.end(), 12, 0);
  const auto mb = modbusReply(regs);
  payload.insert(payload.end(), mb.begin(), mb.end());
  const uint16_t len = static_cast<uint16_t>(payload.size());
  std::vector<uint8_t> f{0xA5, static_cast<uint8_t>(len & 0xFF), static_cast<uint8_t>(len >> 8),
                         0x10, 0x15, static_cast<uint8_t>(seq & 0xFF), static_cast<uint8_t>(seq >> 8),
                         static_cast<uint8_t>(sn), static_cast<uint8_t>(sn >> 8),
                         static_cast<uint8_t>(sn >> 16), static_cast<uint8_t>(sn >> 24)};
  f.insert(f.end(), payload.begin(), payload.end());
  uint8_t sum = 0;
  for (size_t i = 1; i < f.size(); ++i) sum = static_cast<uint8_t>(sum + f[i]);
  f.push_back(sum);
  f.push_back(0x15);
  return f;
}

static uint16_t reqSeq(const std::vector<uint8_t>& w) {
  return static_cast<uint16_t>(w[5] | (w[6] << 8));
}

static void freshWorld() { g_logger.reset(); g_serialLog.clear(); g_nowMs = 1000; }

static SolarmanV5Transport* makeTransport(uint16_t nextSeq) {
  auto* t = new SolarmanV5Transport("192.168.0.9", kSn, 1);
  t->setTimeout(2000);
  t->sequenceNumber = nextSeq;
  return t;
}

static void answerImmediately() {
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] == 0xA5) g_logger.deliverAt(millis(), v5Reply(reqSeq(w), kSn, kGood));
  };
}

// 1) Correct reply accepted, data copied.
static void immediateReply() {
  freshWorld();
  auto* t = makeTransport(10);
  answerImmediately();
  uint16_t out[2] = {0, 0};
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  assert(t->getStatLateDropped() == 0);
  delete t;
  std::cout << "sequence: immediate correct reply accepted PASS\n";
}

// 2) Stale reply (previous sequence) arrives first, then the real answer.
static void staleReplyDropped() {
  freshWorld();
  auto* t = makeTransport(0x20);
  uint16_t out[2] = {0, 0};
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] != 0xA5) return;
    const uint16_t cur = reqSeq(w);
    g_logger.deliverAt(millis() + 50, v5Reply(static_cast<uint16_t>(cur - 1), kSn, kOld));
    g_logger.deliverAt(millis() + 120, v5Reply(cur, kSn, kGood));
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  assert(t->getStatLateDropped() == 1);
  assert(g_serialLog.find("stale reply dropped") != std::string::npos);
  delete t;
  std::cout << "sequence: stale reply dropped, real answer used PASS\n";
}

// 3) Wrap 0xFF -> 0x00 on the request sequence: both directions accepted.
static void wrap255to0() {
  freshWorld();
  auto* t = makeTransport(0xFF);
  answerImmediately();
  uint16_t out[2] = {0, 0};
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111);
  assert(reqSeq(g_logger.writes.back()) == 0x00FF);
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(reqSeq(g_logger.writes.back()) == 0x0100);
  assert(reqSeq(g_logger.writes.back()) == 0x0100);  // low byte 0x00
  assert(t->getStatLateDropped() == 0);
  delete t;
  std::cout << "sequence: wrap 0xFF -> 0x00 accepted PASS\n";
}

// 4) Duplicate of the previous reply arrives during the next request: dropped.
static void duplicateReplyDropped() {
  freshWorld();
  auto* t = makeTransport(0x30);
  answerImmediately();
  uint16_t out[2] = {0, 0};
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] != 0xA5) return;
    g_logger.deliverAt(millis() + 50, v5Reply(0x30, kSn, kOld));   // duplicate of previous answer
    g_logger.deliverAt(millis() + 120, v5Reply(reqSeq(w), kSn, kGood));
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  assert(t->getStatLateDropped() == 1);
  delete t;
  std::cout << "sequence: duplicate reply dropped PASS\n";
}

// 5) Delayed reply inside the timeout budget is still accepted.
static void delayedReplyWithinBudget() {
  freshWorld();
  auto* t = makeTransport(0x40);
  uint16_t out[2] = {0, 0};
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] == 0xA5) g_logger.deliverAt(millis() + 900, v5Reply(reqSeq(w), kSn, kGood));
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  delete t;
  std::cout << "sequence: delayed reply inside budget accepted PASS\n";
}

// 6) Partial TCP packet: the reply is split across three reads.
static void partialTcpReply() {
  freshWorld();
  auto* t = makeTransport(0x50);
  uint16_t out[2] = {0, 0};
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] != 0xA5) return;
    const auto frame = v5Reply(reqSeq(w), kSn, kGood);
    const size_t a = frame.size() / 3, b = frame.size() * 2 / 3;
    g_logger.deliverAt(millis() + 20, std::vector<uint8_t>(frame.begin(), frame.begin() + a));
    g_logger.deliverAt(millis() + 60, std::vector<uint8_t>(frame.begin() + a, frame.begin() + b));
    g_logger.deliverAt(millis() + 100, std::vector<uint8_t>(frame.begin() + b, frame.end()));
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  delete t;
  std::cout << "sequence: partial TCP reply reassembled PASS\n";
}

// 7) Two frames in one TCP read: stale frame first, real frame second.
static void twoFramesInOneRead() {
  freshWorld();
  auto* t = makeTransport(0x60);
  uint16_t out[2] = {0, 0};
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] != 0xA5) return;
    const auto stale = v5Reply(0x5F, kSn, kOld);
    const auto good = v5Reply(reqSeq(w), kSn, kGood);
    std::vector<uint8_t> both(stale.begin(), stale.end());
    both.insert(both.end(), good.begin(), good.end());
    g_logger.deliverAt(millis() + 30, both);
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  assert(t->getStatLateDropped() == 1);
  delete t;
  std::cout << "sequence: two frames in one TCP read (stale + good) PASS\n";
}

// 8) Reconnect: socket drops, next request reconnects and accepts a fresh answer.
static void reconnectAfterDrop() {
  freshWorld();
  auto* t = makeTransport(0x70);
  answerImmediately();
  uint16_t out[2] = {0, 0};
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  const uint32_t reconnectsBefore = t->getStatReconnects();

  g_logger.up = false;                       // TCP link lost
  assert(!t->readHoldingRegisters(0x00A0, 2, out, 64));
  g_logger.up = true;                        // link back
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(t->getStatReconnects() > reconnectsBefore);
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  delete t;
  std::cout << "sequence: reconnect restores polling PASS\n";
}

// 9) Wrong serial number in reply does not replace the configured SN.
static void wrongSerialRejected() {
  freshWorld();
  auto* t = makeTransport(0x80);
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] == 0xA5) g_logger.deliverAt(millis(), v5Reply(reqSeq(w), 123456u, kGood));
  };
  uint16_t out[2] = {0xAAAA, 0xBBBB};
  assert(!t->readHoldingRegisters(0x00A0, 2, out, 64));   // wrong-SN data must not be used
  assert(out[0] == 0xAAAA && out[1] == 0xBBBB);            // output untouched
  assert(t->getSerial() == kSn);                           // configured SN unchanged
  assert(t->getStatWrongSerial() >= 1);
  assert(g_serialLog.find("wrong serial dropped") != std::string::npos);

  // A wrong-SN frame followed by the correct one: only the correct is used.
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] != 0xA5) return;
    g_logger.deliverAt(millis() + 50, v5Reply(reqSeq(w), 123456u, kOld));
    g_logger.deliverAt(millis() + 120, v5Reply(reqSeq(w), kSn, kGood));
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  delete t;
  std::cout << "sequence: wrong serial rejected, correct frame used PASS\n";
}

// 10) Only foreign-sequence replies: honest failure, no garbage in output.
static void onlyForeignRepliesFail() {
  freshWorld();
  auto* t = makeTransport(0x90);
  g_logger.onWrite = [](const std::vector<uint8_t>& w) {
    if (w[0] == 0xA5) g_logger.deliverAt(millis() + 50, v5Reply(0x0166, kSn, kOld));
  };
  uint16_t out[2] = {0, 0};
  assert(!t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0 && out[1] == 0);
  // First attempt gets stale seq -> reconnect+retry once; retry also gets stale.
  assert(t->getStatLateDropped() >= 2);
  delete t;
  std::cout << "sequence: only foreign replies fail, no garbage PASS\n";
}

// 11) Reply left from previous TCP session arrives after reconnect: dropped.
static void staleFromPreviousSession() {
  freshWorld();
  auto* t = makeTransport(0xA0);
  answerImmediately();
  uint16_t out[2] = {0, 0};
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  const uint16_t oldSeq = 0xA0;
  g_logger.up = false;
  assert(!t->readHoldingRegisters(0x00A0, 2, out, 64));
  g_logger.up = true;
  g_logger.onWrite = [oldSeq](const std::vector<uint8_t>& w) {
    if (w[0] != 0xA5) return;
    g_logger.deliverAt(millis() + 40, v5Reply(oldSeq, kSn, kOld));
    g_logger.deliverAt(millis() + 100, v5Reply(reqSeq(w), kSn, kGood));
  };
  assert(t->readHoldingRegisters(0x00A0, 2, out, 64));
  assert(out[0] == 0x1111 && out[1] == 0x2222);
  assert(t->getStatLateDropped() >= 1);
  delete t;
  std::cout << "sequence: stale reply from previous session dropped PASS\n";
}

int main() {
  immediateReply();
  staleReplyDropped();
  wrap255to0();
  duplicateReplyDropped();
  delayedReplyWithinBudget();
  partialTcpReply();
  twoFramesInOneRead();
  reconnectAfterDrop();
  wrongSerialRejected();
  onlyForeignRepliesFail();
  staleFromPreviousSession();
  std::cout << "ALL SOLARMAN SEQUENCE VALIDATION TESTS PASSED\n";
  return 0;
}
