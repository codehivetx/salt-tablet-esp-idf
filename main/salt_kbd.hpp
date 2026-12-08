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

namespace salt {
namespace kbd {

class KeyboardDriver {
public:
    static KeyboardDriver *getInstance();
    virtual ~KeyboardDriver();
    virtual int start() = 0;
    virtual int stop() = 0;

protected:
    KeyboardDriver();
};




}
}

#endif
