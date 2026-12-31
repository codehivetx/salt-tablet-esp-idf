#include "test_util.hpp"

namespace melh {
namespace testutil {

using namespace melh::common;

bool QueueTransport::send(const uint8_t *data, uint32_t len) {
  for (uint32_t i = 0; i < len; i++) {
    fTx.push_back(data[i]);
  }
  return true;
}
uint32_t QueueTransport::recv(uint8_t *buf, uint32_t len) {
  if (len == 0)
    return 0;
  if (fRx.empty()) {
    return 0;
  }
  buf[0] = fRx.front();
  fRx.pop_front();
  return 1;
}
} // namespace testutil
} // namespace melh
