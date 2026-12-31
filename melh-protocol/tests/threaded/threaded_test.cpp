// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

#include <iostream>
#include <thread>

#include "test_util.hpp"
#include <unistd.h>

namespace melh {
namespace threadtest {

testutil::PacketQueue pq;

void serverThread() {
  melh::common::Transport &transport = pq.getA();
  std::cout << "S: Hi this is the server." << std::endl;

  {
    uint8_t buf[BUFSIZ];
    uint32_t len = transport.recv(buf, BUFSIZ);
    std::cout << "S: recv " << len << std::endl;
    if (len > 0) {
      std::cout << "S: r: " << buf[0] << std::endl;
    }
  }

  {
    uint8_t buf[BUFSIZ];
    uint32_t len = transport.recv(buf, BUFSIZ);
    std::cout << "S: recv " << len << std::endl;
    if (len > 0) {
      std::cout << "S: r: " << buf[0] << std::endl;
    }
  }

  {
    uint8_t buf[BUFSIZ];
    uint32_t len = transport.recv(buf, BUFSIZ);
    std::cout << "S: recv " << len << std::endl;
    if (len > 0) {
      std::cout << "S: r: " << buf[0] << std::endl;
    }
  }

  std::cout << "S: bye." << std::endl;
}

void clientThread() {
  melh::common::Transport &transport = pq.getB();
  std::cout << "C: Hi this is the client." << std::endl;
  uint8_t d[3];
  d[0] = 'a';
  d[1] = 'b';
  d[2] = 'c';
  const uint8_t *data = d;
  const uint32_t len = 3;
  int n = transport.send(data, len);

  std::cout << "C: sent " << n << std::endl;

  std::cout << "C: bye." << std::endl;
}

} // namespace threadtest
} // namespace melh

// Threaded integration test linking the melh client and server libraries.
int main(int argc, const char **argv) {
  std::thread c(melh::threadtest::clientThread);
  sleep(3);
  std::thread s(melh::threadtest::serverThread);

  c.join();

  sleep(3);

  s.join();

  return 0;
}