// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

#include "test_util.hpp"

#include <random>

namespace melh {
namespace test {

bool QueueTransport::send(const uint8_t *data, uint32_t len) {
  if (len == 0 || data == nullptr)
    return true;

  std::lock_guard<std::mutex> lock(mtx);
  for (uint32_t i = 0; i < len; i++) {
    fTx.push_back(data[i]);
  }
  return true;
}

uint32_t QueueTransport::recv(uint8_t *buf, uint32_t len) {
  if (len == 0 || buf == nullptr)
    return 0;

  std::lock_guard<std::mutex> lock(mtx);
  uint32_t count = 0;
  while (count < len && !fRx.empty()) {
    buf[count++] = fRx.front();
    fRx.pop_front();
  }
  return count;
}

ScrambledHalfDuplexTransport::ScrambledHalfDuplexTransport(
    ByteDeque &tx, ByteDeque &rx, Side side, std::mutex &globalMtx,
    std::condition_variable &cv)
    : fTx(tx), fRx(rx), fSide(side), fGlobalMtx(globalMtx), fCv(cv) {}

bool ScrambledHalfDuplexTransport::send(const uint8_t *data, uint32_t len) {
  if (len == 0 || data == nullptr)
    return true;

  std::lock_guard<std::mutex> lock(fGlobalMtx);
  for (uint32_t i = 0; i < len; i++) {
    uint8_t byte = data[i];
    if (fScrambleEnabled && shouldScramble()) {
      byte ^= 0xFF;
    }
    fTx.push_back(byte);
  }
  fCv.notify_all();
  return true;
}

uint32_t ScrambledHalfDuplexTransport::recv(uint8_t *buf, uint32_t len) {
  if (len == 0 || buf == nullptr)
    return 0;

  std::lock_guard<std::mutex> lock(fGlobalMtx);
  uint32_t count = 0;
  while (count < len && !fRx.empty()) {
    buf[count++] = fRx.front();
    fRx.pop_front();
  }
  return count;
}

void ScrambledHalfDuplexTransport::setScrambleEnabled(bool enabled) {
  fScrambleEnabled = enabled;
}

bool ScrambledHalfDuplexTransport::shouldScramble() {
  // 1% probability; guarded by fGlobalMtx in send().
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static std::uniform_int_distribution<> dist(0, 99);
  return dist(gen) == 0;
}

ScrambledPacketQueue::ScrambledPacketQueue()
    : TransportHarness(aTransport, bTransport),
      aTransport(aTx, aRx, ScrambledHalfDuplexTransport::Side::A, globalMtx,
                 cv),
      bTransport(bTx, bRx, ScrambledHalfDuplexTransport::Side::B, globalMtx,
                 cv) {
  workerThread = std::thread(&ScrambledPacketQueue::workerLoop, this);
}

ScrambledPacketQueue::~ScrambledPacketQueue() {
  {
    std::lock_guard<std::mutex> lock(globalMtx);
    gRunning = false;
  }
  cv.notify_all();
  if (workerThread.joinable()) {
    workerThread.join();
  }
}

void ScrambledPacketQueue::setScrambleEnabled(bool enabled) {
  std::lock_guard<std::mutex> lock(globalMtx);
  aTransport.setScrambleEnabled(enabled);
  bTransport.setScrambleEnabled(enabled);
}

void ScrambledPacketQueue::setWorkerPaused(bool paused) {
  {
    std::lock_guard<std::mutex> lock(globalMtx);
    fWorkerPaused = paused;
  }
  cv.notify_all();
}

void ScrambledPacketQueue::workerLoop() {
  std::unique_lock<std::mutex> lock(globalMtx);
  while (gRunning) {
    cv.wait(lock, [this] {
      return !gRunning || (!fWorkerPaused && (!aTx.empty() || !bTx.empty()));
    });
    if (!gRunning)
      break;
    handleCollision();
  }
}

void ScrambledPacketQueue::handleCollision() {
  // On a half-duplex bus, overlapping transmissions XOR together and both
  // sides see the combined signal. Any trailing bytes from the longer
  // transmission reach the other side uncorrupted.
  while (!aTx.empty() && !bTx.empty()) {
    const uint8_t combined = aTx.front() ^ bTx.front();
    aTx.pop_front();
    bTx.pop_front();
    aRx.push_back(combined);
    bRx.push_back(combined);
  }
  while (!aTx.empty()) {
    bRx.push_back(aTx.front());
    aTx.pop_front();
  }
  while (!bTx.empty()) {
    aRx.push_back(bTx.front());
    bTx.pop_front();
  }
}

} // namespace test
} // namespace melh
