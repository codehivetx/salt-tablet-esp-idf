#ifndef _SALT_DISPATCHER
#define _SALT_DISPATCHER

#include <memory>
#include "salt_dispatcher.hpp"
namespace salt
{

    /** template that can recieve a T */
    template <typename T>
    class Receiver
    {
    public:
        virtual int receive(const T &t) = 0;
    };

    /** template that can dispatch to a receiver of a T */
    template <typename T>
    class Dispatcher
    {
    public:
        Dispatcher() : receiver() {}
        Dispatcher(Receiver<T> *adopt) : receiver(adopt) {}
        int dispatch(const T &t)
        {
            if (receiver.get() != nullptr)
            {
                return receiver->receive(t);
            }
            return 0; // TODO: -1?
        }
        void adopt(Receiver<T> *adoptedReciever)
        {
            receiver.reset(adoptedReciever);
        }

    private:
        std::unique_ptr<Receiver<T>> receiver;
    // TODO: >1 receiver (deque)
    };

}

#endif