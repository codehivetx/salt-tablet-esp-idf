#ifndef _SALT_KEY_DRIVER
#define _SALT_KEY_DRIVER

#include "salt_kbd.hpp"

namespace salt {
namespace kbd {

namespace engine {

/**
 * additional keys
 * TODO: we might be better off just using special kchars - or widening the kchar type to be a
 * struct.
 */
enum EFrameKey { kEscape, kLeftArrow, kRightArrow, kUpArrow, kDownArrow };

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
    /** adopt a frame key receiver */
    void adopt(Receiver<EFrameKey> *adoptReceiver) { frameKeyDispatcher.adopt(adoptReceiver); }

  protected:
    KeyEngine();
    Dispatcher<kchar> kcharDispatcher;
    Dispatcher<EFrameKey> frameKeyDispatcher;
};

} // namespace engine
} // namespace kbd
} // namespace salt

#endif