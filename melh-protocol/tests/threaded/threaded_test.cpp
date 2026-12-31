// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include <gtest/gtest.h>

#include "test_util.hpp"
#include <unistd.h>

namespace melh {
namespace threadtest {

namespace bytetest {

testutil::PacketQueue pq;

void serverThread() {
  melh::common::Transport &transport = pq.getA();
  std::cout << "S: Hi this is the server." << std::endl;

  uint8_t buf[BUFSIZ];
  uint32_t len = transport.recv(buf, sizeof(buf));

  // Validate received data
  if (len != 3) {
    std::cerr << "S: Unexpected receive length: " << len << std::endl;
  }
  ASSERT_EQ(len, 3);

  if (buf[0] != 0x00 || buf[1] != 0x11 || buf[2] != 0x22) {
    std::cerr << "S: Data mismatch! Expected [0x00, 0x11, 0x22], got ["
              << std::hex << static_cast<int>(buf[0]) << ", 0x"
              << static_cast<int>(buf[1]) << ", 0x" << static_cast<int>(buf[2])
              << "]" << std::dec << std::endl;
    GTEST_FAIL();
  }

  std::cout << "S: recv " << len << std::endl;
  std::cout << "S: Data validated successfully!" << std::endl;

  std::cout << "S: bye." << std::endl;
}

void clientThread() {
  melh::common::Transport &transport = pq.getB();
  std::cout << "C: Hi this is the client." << std::endl;

  uint8_t d[3];
  d[0] = 0x00;
  d[1] = 0x11;
  d[2] = 0x22;
  const uint8_t *data = d;
  const uint32_t len = 3;

  bool n = transport.send(data, len);

  // Validate send result
  if (n != true) {
    std::cerr << "C: Send failed - sent " << n << " of " << len << " bytes"
              << std::endl;
    GTEST_FAIL();
    return;
  }

  std::cout << "C: sent " << len << std::endl;
  std::cout << "C: Data sent successfully!" << std::endl;

  std::cout << "C: bye." << std::endl;
}

// Threaded integration test linking the melh client and server libraries.
TEST(MelhThreaded, ByteTest) {
  std::thread c(clientThread);
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  std::thread s(serverThread);

  c.join();

  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  s.join();
}

} // namespace bytetest

} // namespace threadtest
} // namespace melh
