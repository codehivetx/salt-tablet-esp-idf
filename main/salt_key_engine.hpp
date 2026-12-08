 #ifndef _SALT_KEY_DRIVER
 #define _SALT_KEY_DRIVER

#include "salt_kbd.hpp"

namespace salt {
namespace kbd {

namespace engine {

/**
 * A key engine takes in key events and  turns them into chars.
 * Simple, right?  Hahahahahahaha.
 */
class KeyEngine : public Receiver<key_event_t> {
public:
    /**
     * create a new instance of the key engine
     * @param adoptReceiver the char receiver to use
     */
    static KeyEngine *createInstance(Receiver<kchar> *adoptReceiver);
protected:
    KeyEngine();
    Dispatcher<kchar> kcharDispatcher;
};

}
}
}

#endif