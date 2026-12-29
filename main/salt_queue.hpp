#ifndef SALT_QUEUE_HPP
#define SALT_QUEUE_HPP

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <type_traits>

namespace salt {
template <typename T> class Queue {
    static_assert(std::is_trivially_copyable<T>::value,
                  "FreeRTOS queues copy raw bytes; T must be trivially copyable");

  public:
    explicit Queue(UBaseType_t len);
    ~Queue();

    Queue(const Queue &) = delete;
    Queue &operator=(const Queue &) = delete;

    bool ok() const noexcept;
    BaseType_t send(const T &item, TickType_t ticksToWait = portMAX_DELAY);
    BaseType_t receive(T &item, TickType_t ticksToWait = portMAX_DELAY);

  private:
    QueueHandle_t fQueue;
};

} // namespace salt

#include "salt_queue_impl.hpp"

#endif
