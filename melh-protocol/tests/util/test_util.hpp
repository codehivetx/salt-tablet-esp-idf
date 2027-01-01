#ifndef TEST_UTIL_HPP
#define TEST_UTIL_HPP

#include "melh/common/melh_transport.hpp"
#include <deque>
#include <thread>
#include <mutex>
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
  QueueTransport(ByteDeque &tx, ByteDeque &rx) : fTx(tx), fRx(rx), mtx() {}

  bool send(const uint8_t *data, uint32_t len);
  uint32_t recv(uint8_t *buf, uint32_t len);

private:
  ByteDeque &fTx;
  ByteDeque &fRx;
  std::mutex mtx;
};

class PacketQueue : public TransportHarness {
public:
  PacketQueue()
      : aDeque(), bDeque(), aTransport(aDeque, bDeque),
        bTransport(bDeque, aDeque), TransportHarness(aTransport, bTransport) {}

private:
  ByteDeque aDeque;
  ByteDeque bDeque;
  QueueTransport aTransport;
  QueueTransport bTransport;
};

/**
 * ScrambledHalfDuplexTransport - Simulates RS-485 half-duplex link with:
 * - Pseudorandom byte scrambling (1% probability)
 * - Collision detection and XOR resolution when both sides write simultaneously
 */
class ScrambledHalfDuplexTransport : public melh::common::Transport {
public:
  ScrambledHalfDuplexTransport(ByteDeque &txa, ByteDeque &rxb, ByteDeque &txb,
                               ByteDeque &rxa);

  bool send(const uint8_t *data, uint32_t len) override;
  uint32_t recv(uint8_t *buf, uint32_t len) override;

  // Get other side's queue for collision handling
  ByteDeque &getOtherQueue();
  void handleCollision();
  bool shouldScramble();

private:
  enum class Side { A, B };
  enum class State { IDLE, A_SENDING, B_SENDING };

  // Queue references - A owns txa and rxb, B owns txb and rxa
  ByteDeque &ftxa;
  ByteDeque &frxB;
  ByteDeque &ftxb;
  ByteDeque &fra;

  State globalState = State::IDLE;
  Side side = Side::A;

  std::mutex globalMtx;
  std::thread workerThread;
  bool scrambleEnabled;
};

} // namespace test
} // namespace melh

#endif
