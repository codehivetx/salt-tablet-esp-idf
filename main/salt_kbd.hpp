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
#include "salt_dispatcher.hpp"
namespace salt {
namespace kbd {


/**
 * Protocol types for HidEvents
 */
enum EProto {
    kNone = 0,
    kKeyboard = 1,
    kMouse = 2
};

/**
 * Protocol events for HidEvent
 */
enum EProtoEvent {
    kDisconnected,
    kConnected
};

/**
 * This is fired when a device is plugged or unplugged.
 */
class HidEvent {
    public:
        EProto proto;
        EProtoEvent event;
};


/**
 * This is the low level key event, showing that a specific scancode
 * is pressed or released.
 */
struct key_event_t {
    enum key_state {
        KEY_STATE_PRESSED = 0x00,
        KEY_STATE_RELEASED = 0x01
    } state;
    /** Modifier bitset: see HID_LEFT_SHIFT etc. */
    uint8_t modifier;
    /** Scancodes: See HID_KEY_A etc */
    uint8_t key_code;
};

class KeyboardDriver {
public:
    /** new up the default keyboard driver */
    static KeyboardDriver *getInstance();
    virtual ~KeyboardDriver();
    /** Call this to begin the keyboard's threads and such */
    virtual int start() = 0;
    /** Call to shut down the keyboard's threads */
    virtual int stop() = 0;

    /** Call this to receive low level key events */
    void adopt(Receiver<key_event_t> *adoptReceiver);
    /** Call this to receive HID events (plug, unplug) */
    void adopt(Receiver<HidEvent> *adoptReceiver);

protected:
    KeyboardDriver();

    int receiveKeyScan(const key_event_t& e);
    int receiveHidEvent(const HidEvent& e);

    Dispatcher<key_event_t> scanReceiver;
    Dispatcher<HidEvent> hidReceiver;
};

/** The char type to use… for now. TODO: ASCII, should be utf*/
typedef char8_t kchar;
// typedef char16_t kchar;

}
}

#endif
