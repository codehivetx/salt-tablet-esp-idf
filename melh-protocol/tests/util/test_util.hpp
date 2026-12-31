#ifndef TEST_UTIL_HPP
#define TEST_UTIL_HPP

#include "melh/common/melh_transport.hpp"
#include <deque>

namespace melh {
    namespace testutil {

        using namespace melh::common;

        typedef std::deque<uint8_t> ByteDeque;

        // two transports yoked together for testing
        class TransportHarness
        {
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
                QueueTransport(ByteDeque& tx, ByteDeque& rx) : 
                    fTx(tx), fRx(rx) {}

                bool send(const uint8_t *data, uint32_t len) override;
                uint32_t recv(const uint8_t *buf, uint32_t len) override;

            private:
                ByteDeque &fTx;
                ByteDeque &fRx;
        };

        class PacketQueue : public TransportHarness {
            private:
                ByteDeque aDeque;
                ByteDeque bDeque;

        };

    }
}

#endif