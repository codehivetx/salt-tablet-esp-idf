#ifndef SALT_QUEUE_IMPL_HPP
#define SALT_QUEUE_IMPL_HPP

#include "salt_queue.hpp"

namespace salt
{
    template <typename T>
    Queue<T>::Queue(UBaseType_t len) : fQueue(xQueueCreate(len, sizeof(T)))
    {
    }

    template <typename T>
    Queue<T>::~Queue()
    {
        if (fQueue != nullptr)
        {
            vQueueDelete(fQueue);
        }
    }

    template <typename T>
    bool Queue<T>::ok() const noexcept
    {
        return fQueue != nullptr;
    }

    template <typename T>
    BaseType_t Queue<T>::send(const T &item, TickType_t ticksToWait)
    {
        if (!ok())
        {
            return pdFAIL;
        }
        return xQueueSend(fQueue, &item, ticksToWait);
    }

    template <typename T>
    BaseType_t Queue<T>::receive(T &item, TickType_t ticksToWait)
    {
        if (!ok())
        {
            return pdFAIL;
        }
        return xQueueReceive(fQueue, &item, ticksToWait);
    }
}

#endif
