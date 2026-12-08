/**
 * Salt Keyboard
 * 
 * SPDX-License-Identifier: Apache-2.0
 * 
 * The internals of this are a bit of a mess, 
 * so we have abstractions iin this header file
 */

 #ifndef _SALT_KBD
 #define _SALT_KBD

#include <memory>
namespace salt {
namespace kbd {

/** template that can recieve a T */
template <typename T>
class Receiver {
    public:
        virtual int receive(const T &t) = 0;
};

/** template that can dispatch to a receiver of a T */
template <typename T>
class Dispatcher {
    public:
        Dispatcher() : receiver() {}
        Dispatcher(Receiver<T>* adopt) : receiver(adopt) {}
        int dispatch(const T &t) {
            if(receiver.get() != nullptr) {
                return receiver->receive(t);
            }
            return 0; // TODO: -1? 
        }
        void adopt(Receiver<T> *adoptedReciever) {
            receiver.reset(adoptedReciever);
        }
    private:
        std::unique_ptr<Receiver<T>> receiver;

};


enum EProto {
    kNone = 0,
    kKeyboard = 1,
    kMouse = 2
};

enum EProtoEvent {
    kDisconnected,
    kConnected
};

class HidEvent {
    public:
        EProto proto;
        EProtoEvent event;
};



struct key_event_t {
    enum key_state {
        KEY_STATE_PRESSED = 0x00,
        KEY_STATE_RELEASED = 0x01
    } state;
    uint8_t modifier;
    uint8_t key_code;
};

class KeyboardDriver {
public:
    static KeyboardDriver *getInstance();
    virtual ~KeyboardDriver();
    virtual int start() = 0;
    virtual int stop() = 0;

    void adopt(Receiver<key_event_t> *adoptReceiver);
    void adopt(Receiver<HidEvent> *adoptReceiver);

protected:
    KeyboardDriver();

    int receiveKeyScan(const key_event_t& e);
    int receiveHidEvent(const HidEvent& e);

    Dispatcher<key_event_t> scanReceiver;
    Dispatcher<HidEvent> hidReceiver;
};

/** The char type to use… for now */
typedef char8_t kchar;
// typedef char16_t kchar;

}
}

#endif
