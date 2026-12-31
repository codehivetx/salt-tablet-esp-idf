#include "test_util.hpp"

namespace melh {
namespace testutil {

using namespace melh::common;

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
  uint32_t count = 0;
  // quick check before mutex
  if (len == 0 || buf == nullptr)
    return count;
  std::lock_guard<std::mutex> lock(this->mtx);
  while ((len--) > 0 && !fRx.empty()) {
    buf[count++] = fRx.front();
    fRx.pop_front();
  }
  return count;
}

} // namespace testutil
} // namespace melh
