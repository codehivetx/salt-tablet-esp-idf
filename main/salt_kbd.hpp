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

class AbstractKeyboardDriver {
public:
    static AbstractKeyboardDriver *getInstance();
    virtual ~AbstractKeyboardDriver();
    virtual int start();
    virtual int stop();

private:
    AbstractKeyboardDriver();
};




}
}

#endif
