#ifndef TEST_UTIL_HPP
#define TEST_UTIL_HPP

#include "melh/common/melh_transport.hpp"
#include <chrono>
#include <deque>
#include <mutex>

namespace melh {
namespace testutil {

using namespace melh::common;

typedef std::deque<uint8_t> ByteDeque;

// two transports yoked together for testing
class TransportHarness {
public:
  virtual ~TransportHarness() {}
  Transport &getA() { return *fA; }
  Transport &getB() { return *fB; }

protected:
  TransportHarness(Transport &a, Transport &b) : fA(&a), fB(&b) {}

private:
  Transport *fA;
  Transport *fB;
};

class QueueTransport : public Transport {
public:
  QueueTransport(ByteDeque &tx, ByteDeque &rx) : fTx(tx), fRx(rx), mtx() {}

  bool send(const uint8_t *data, uint32_t len) override;
  uint32_t recv(uint8_t *buf, uint32_t len) override;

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

} // namespace testutil
} // namespace melh

#endif
