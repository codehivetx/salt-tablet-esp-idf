// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstdio>
#include <thread>

#include "test_util.hpp"

namespace melh {
namespace test {
namespace bytetest {

uint32_t recvWithTimeout(melh::common::Transport &transport, uint8_t *buf,
                         uint32_t len, uint32_t expected) {
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(2);
  uint32_t total = 0;
  while (std::chrono::steady_clock::now() < deadline && total < expected) {
    total += transport.recv(buf + total, len - total);
    if (total < expected) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }
  return total;
}

bool serverThread(melh::common::Transport &transport) {
  uint8_t buf[BUFSIZ];
  const uint32_t len = transport.recv(buf, sizeof(buf));
  return len == 3 && buf[0] == 0x00 && buf[1] == 0x11 && buf[2] == 0x22;
}

bool clientThread(melh::common::Transport &transport) {
  const uint8_t d[3] = {0x00, 0x11, 0x22};
  return transport.send(d, sizeof(d));
}

// Threaded integration test linking the melh client and server libraries.
TEST(MelhThreaded, ByteTest) {
  PacketQueue pq;
  bool clientOk = false;
  bool serverOk = false;

  std::thread c([&] { clientOk = clientThread(pq.getB()); });
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  std::thread s([&] { serverOk = serverThread(pq.getA()); });

  c.join();
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  s.join();

  EXPECT_TRUE(clientOk);
  EXPECT_TRUE(serverOk);
}

TEST(MelhThreaded, ScrambledCleanTransfer) {
  ScrambledPacketQueue spq;
  spq.setScrambleEnabled(false);
  spq.setWorkerPaused(true);

  const uint8_t data[] = {0x01, 0x23, 0x45, 0x67};
  ASSERT_TRUE(spq.getA().send(data, sizeof(data)));
  spq.setWorkerPaused(false);

  std::array<uint8_t, 8> bBuf{};
  const uint32_t bLen =
      recvWithTimeout(spq.getB(), bBuf.data(), bBuf.size(), sizeof(data));
  ASSERT_EQ(bLen, sizeof(data));
  for (uint32_t i = 0; i < sizeof(data); i++) {
    EXPECT_EQ(bBuf[i], data[i]);
  }

  std::array<uint8_t, 8> aBuf{};
  EXPECT_EQ(spq.getA().recv(aBuf.data(), aBuf.size()), 0u);
}

TEST(MelhThreaded, ScrambledCollisionXor) {
  ScrambledPacketQueue spq;
  spq.setScrambleEnabled(false);
  spq.setWorkerPaused(true);

  const uint8_t aData[] = {0xAA, 0x11, 0x22, 0x33};
  const uint8_t bData[] = {0x55, 0xFF, 0x44};
  ASSERT_TRUE(spq.getA().send(aData, sizeof(aData)));
  ASSERT_TRUE(spq.getB().send(bData, sizeof(bData)));
  spq.setWorkerPaused(false);

  // Three overlapping bytes XOR together; the trailing 0x33 from A reaches B.
  const std::array<uint8_t, 3> expectedA = {0xFF, 0xEE, 0x66};
  const std::array<uint8_t, 4> expectedB = {0xFF, 0xEE, 0x66, 0x33};

  std::array<uint8_t, 8> aBuf{};
  std::array<uint8_t, 8> bBuf{};
  const uint32_t aLen =
      recvWithTimeout(spq.getA(), aBuf.data(), aBuf.size(), expectedA.size());
  const uint32_t bLen =
      recvWithTimeout(spq.getB(), bBuf.data(), bBuf.size(), expectedB.size());

  ASSERT_EQ(aLen, expectedA.size());
  ASSERT_EQ(bLen, expectedB.size());
  for (uint32_t i = 0; i < aLen; i++) {
    EXPECT_EQ(aBuf[i], expectedA[i]);
  }
  for (uint32_t i = 0; i < bLen; i++) {
    EXPECT_EQ(bBuf[i], expectedB[i]);
  }
}

TEST(MelhThreaded, ScrambledSimultaneousThreads) {
  ScrambledPacketQueue spq;
  spq.setScrambleEnabled(false);
  constexpr uint32_t kLen = 64;
  std::array<uint8_t, kLen> aData{};
  std::array<uint8_t, kLen> bData{};
  for (uint32_t i = 0; i < kLen; i++) {
    aData[i] = static_cast<uint8_t>(i);
    bData[i] = static_cast<uint8_t>(0xFF - i);
  }

  std::array<uint8_t, kLen> aBuf{};
  std::array<uint8_t, kLen> bBuf{};
  bool aSent = false;
  bool bSent = false;
  uint32_t aReceived = 0;
  uint32_t bReceived = 0;

  std::thread a([&] {
    aSent = spq.getA().send(aData.data(), kLen);
    aReceived = recvWithTimeout(spq.getA(), aBuf.data(), kLen, kLen);
  });
  std::thread b([&] {
    bSent = spq.getB().send(bData.data(), kLen);
    bReceived = recvWithTimeout(spq.getB(), bBuf.data(), kLen, kLen);
  });
  a.join();
  b.join();

  EXPECT_TRUE(aSent);
  EXPECT_TRUE(bSent);
  EXPECT_EQ(aReceived, kLen);
  EXPECT_EQ(bReceived, kLen);
  // For each byte, A sees either B's clean byte or the XOR of both bytes;
  // B sees either A's clean byte or the same XOR result.
  for (uint32_t i = 0; i < kLen; i++) {
    const uint8_t xorByte = aData[i] ^ bData[i];
    EXPECT_TRUE(aBuf[i] == bData[i] || aBuf[i] == xorByte) << "at " << i;
    EXPECT_TRUE(bBuf[i] == aData[i] || bBuf[i] == xorByte) << "at " << i;
  }
}

} // namespace bytetest
} // namespace test
} // namespace melh
