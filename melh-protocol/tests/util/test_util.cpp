#include "test_util.hpp"
#include <chrono>
#include <mutex>
#include <random>
#include <thread>

namespace melh {
namespace test {

typedef std::deque<uint8_t> ByteDeque;

bool QueueTransport::send(const uint8_t *data, uint32_t len) {
  if (len == 0 || data == nullptr)
    return true;
  std::lock_guard<std::mutex> lock(this->mtx);
  for (uint32_t i = 0; i < len; i++) {
    fTx.push_back(data[i]);
  }
  return true;
}

uint32_t QueueTransport::recv(uint8_t *buf, uint32_t len) {
  if (len == 0 || buf == nullptr)
    return 0;
  std::lock_guard<std::mutex> lock(this->mtx);
  uint32_t count = 0;
  while ((len--) > 0 && !fRx.empty()) {
    buf[count++] = fRx.front();
    fRx.pop_front();
  }
  return count;
}

ScrambledHalfDuplexTransport::ScrambledHalfDuplexTransport(ByteDeque &txa,
                                                           ByteDeque &rxb,
                                                           ByteDeque &txb,
                                                           ByteDeque &rxa)
    : ftxa(txa), frxB(rxb), ftxb(txb), fra(rxa), globalState(State::IDLE),
      side(Side::A), scrambleEnabled(true) {}

bool ScrambledHalfDuplexTransport::send(const uint8_t *data, uint32_t len) {
  if (len == 0 || data == nullptr)
    return true;

  std::lock_guard<std::mutex> lock(globalMtx);

  if (side == Side::A) {
    globalState = State::A_SENDING;
  } else {
    globalState = State::B_SENDING;
  }

  bool success = true;
  for (uint32_t i = 0; i < len; i++) {
    uint8_t byte = data[i];

    // Apply 1% pseudorandom scrambling if enabled
    if (shouldScramble()) {
      byte ^= 0xFF;
    }

    std::lock_guard<std::mutex> lockTx(globalMtx);

    if (side == Side::A) {
      ftxa.push_back(byte);
    } else {
      ftxb.push_back(byte);
    }
  }

  return success;
}

uint32_t ScrambledHalfDuplexTransport::recv(uint8_t *buf, uint32_t len) {
  if (len == 0 || buf == nullptr)
    return 0;

  std::lock_guard<std::mutex> lock(globalMtx);

  // Ensure we're not in a collision state
  if (globalState != State::IDLE) {
    handleCollision();
  }

  uint32_t count = 0;

  // A reads from B's queue, B reads from A's queue
  while ((len--) > 0 && !getOtherQueue().empty()) {
    if (side == Side::A) {
      buf[count++] = frxB.front();
      frxB.pop_front();
    } else {
      buf[count++] = fra.front();
      fra.pop_front();
    }
  }
  return count;
}

ByteDeque &ScrambledHalfDuplexTransport::getOtherQueue() {
  if (side == Side::A) {
    return ftxb;
  } else {
    return fra;
  }
}

void ScrambledHalfDuplexTransport::handleCollision() {
  // When collision occurs, both sides XOR their bytes and push to each other's
  // queues
  uint8_t aData[256];
  uint8_t bData[256];
  uint32_t aLen = 0;
  uint32_t bLen = 0;

  // Copy both queues while holding the lock
  if (side == Side::A) {
    for (uint32_t i = 0; i < frxB.size() && i < 256; i++) {
      bData[i] = frxB.front();
      bLen++;
      frxB.pop_front();
    }

    // Push A's bytes to B, and XORed result to B's queue
    for (uint32_t i = 0; i < ftxa.size() && i < 256; i++) {
      uint8_t byte = ftxa.front();
      ftxa.pop_front();

      if (byte == bData[i] || aLen == 0 || bLen == 0) {
        // XOR collision resolution
        frxB.push_back(byte ^ bData[i]);
      } else {
        frxB.push_back(byte);
      }
    }

    globalState = State::IDLE;
  } else {
    for (uint32_t i = 0; i < ftxa.size() && i < 256; i++) {
      aData[i] = ftxa.front();
      aLen++;
      ftxa.pop_front();
    }

    // Push B's bytes to A, and XORed result to A's queue
    for (uint32_t i = 0; i < frxB.size() && i < 256; i++) {
      uint8_t byte = frxB.front();
      frxB.pop_front();

      if (byte == aData[i] || aLen == 0 || bLen == 0) {
        // XOR collision resolution
        fra.push_back(byte ^ aData[i]);
      } else {
        fra.push_back(byte);
      }
    }

    globalState = State::IDLE;
  }
}

bool ScrambledHalfDuplexTransport::shouldScramble() {
  if (!scrambleEnabled)
    return false;

  // 1% probability using rand()
  return (std::rand() % 100) == 0;
}

} // namespace test
} // namespace melh
