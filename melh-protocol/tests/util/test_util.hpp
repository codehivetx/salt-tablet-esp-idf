// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

#ifndef TEST_UTIL_HPP
#define TEST_UTIL_HPP

#include "melh/common/melh_transport.hpp"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace melh {
namespace test {

typedef std::deque<uint8_t> ByteDeque;

// two transports yoked together for testing
class TransportHarness {
public:
  virtual ~TransportHarness() {}
  melh::common::Transport &getA() { return *fA; }
  melh::common::Transport &getB() { return *fB; }

protected:
  TransportHarness(melh::common::Transport &a, melh::common::Transport &b)
      : fA(&a), fB(&b) {}

private:
  melh::common::Transport *fA;
  melh::common::Transport *fB;
};

class QueueTransport : public melh::common::Transport {
public:
  QueueTransport(ByteDeque &tx, ByteDeque &rx, std::mutex &mtx)
      : fTx(tx), fRx(rx), mtx(mtx) {}

  bool send(const uint8_t *data, uint32_t len) override;
  uint32_t recv(uint8_t *buf, uint32_t len) override;

private:
  ByteDeque &fTx;
  ByteDeque &fRx;
  std::mutex &mtx;
};

class PacketQueue : public TransportHarness {
public:
  PacketQueue()
      : TransportHarness(aTransport, bTransport), aDeque(), bDeque(), mtx(),
        aTransport(aDeque, bDeque, mtx), bTransport(bDeque, aDeque, mtx) {}

private:
  ByteDeque aDeque;
  ByteDeque bDeque;
  std::mutex mtx;
  QueueTransport aTransport;
  QueueTransport bTransport;
};

/**
 * ScrambledHalfDuplexTransport - One end of an RS-485 half-duplex link:
 * - Pseudorandom byte scrambling (1% probability)
 * - Bytes are queued on the shared bus; collision/XOR resolution is performed
 *   by ScrambledPacketQueue's worker under the shared global mutex.
 */
class ScrambledHalfDuplexTransport : public melh::common::Transport {
public:
  enum class Side { A, B };

  ScrambledHalfDuplexTransport(ByteDeque &tx, ByteDeque &rx, Side side,
                               std::mutex &globalMtx,
                               std::condition_variable &cv);

  bool send(const uint8_t *data, uint32_t len) override;
  uint32_t recv(uint8_t *buf, uint32_t len) override;

  void setScrambleEnabled(bool enabled);

private:
  friend class ScrambledPacketQueue;
  bool shouldScramble();

  ByteDeque &fTx; // bytes this side has put on the bus
  ByteDeque &fRx; // bytes delivered to this side
  Side fSide;
  std::mutex &fGlobalMtx;
  std::condition_variable &fCv;
  bool fScrambleEnabled = true;
};

/**
 * ScrambledPacketQueue - Wrapper that owns two ScrambledHalfDuplexTransport
 * instances (one per side) along with the shared mutex and worker thread that
 * resolve half-duplex collisions between them.
 */
class ScrambledPacketQueue : public TransportHarness {
public:
  ScrambledPacketQueue();
  ~ScrambledPacketQueue() override;

  ScrambledPacketQueue(const ScrambledPacketQueue &) = delete;
  ScrambledPacketQueue &operator=(const ScrambledPacketQueue &) = delete;

  void setScrambleEnabled(bool enabled);

  // Pausing the worker lets tests queue simultaneous transmissions to force
  // a collision before the bus is drained.
  void setWorkerPaused(bool paused);

private:
  void workerLoop();
  void handleCollision(); // called with globalMtx held

  std::mutex globalMtx;
  std::condition_variable cv;
  bool gRunning = true;
  bool fWorkerPaused = false;

  ByteDeque aTx; // pending bus bytes from A
  ByteDeque bTx; // pending bus bytes from B
  ByteDeque aRx; // bytes delivered to A
  ByteDeque bRx; // bytes delivered to B

  ScrambledHalfDuplexTransport aTransport;
  ScrambledHalfDuplexTransport bTransport;
  std::thread workerThread;
};

} // namespace test
} // namespace melh

#endif
