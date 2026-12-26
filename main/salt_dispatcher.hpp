#ifndef _SALT_DISPATCHER
#define _SALT_DISPATCHER

#include <memory>
namespace salt
{

    /** template that can recieve a T */
    template <typename T>
    class Receiver
    {
    public:
        virtual int receive(const T &t) = 0;
    };

    /** template that can dispatch to a receiver of a T.
     *  Note: single receiver only; adopt() replaces the previous one.
     */
    template <typename T>
    class Dispatcher
    {
    public:
        Dispatcher() : receiver() {}
        Dispatcher(Receiver<T> *adoptedReceiver) : receiver(adoptedReceiver) {}
        int dispatch(const T &t)
        {
            if (receiver.get() != nullptr)
            {
                return receiver->receive(t);
            }
            return 0;
        }
        void adopt(Receiver<T> *adoptedReceiver)
        {
            receiver.reset(adoptedReceiver);
        }

    private:
        std::unique_ptr<Receiver<T>> receiver;
    };

}

#endif