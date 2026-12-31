#include "test_util.hpp"

namespace melh
{
    namespace testutil
    {

        using namespace melh::common;

        bool QueueTransport::send(const uint8_t *data, uint32_t len)
        {
            return false;
        }
        uint32_t QueueTransport::recv(const uint8_t *buf, uint32_t len)
        {
            return -1;
        }
    }
}
