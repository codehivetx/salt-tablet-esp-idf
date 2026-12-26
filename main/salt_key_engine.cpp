#include "salt_key_engine.hpp"

#include "esp_log.h"
#include "usb/hid_host.h"
#include "usb/hid_usage_keyboard.h"

namespace salt
{

    namespace kbd
    {

        namespace engine
        {

            const char *TAG = "salt_key_engine";

            // --- ascii ----

            namespace ascii
            {

                class AsciiEngine : public KeyEngine
                {
                public:
                    AsciiEngine();
                    virtual ~AsciiEngine();
                    int receive(const key_event_t &e) override;
                };

                AsciiEngine::AsciiEngine() {}
                AsciiEngine::~AsciiEngine() {}

/* Main char symbol for ENTER key */
#define KEYBOARD_ENTER_MAIN_CHAR '\r'
/* When set to 1, numbers entered from the numeric keypad while ALT is pressed will be escaped */
#define KEYBOARD_ENTER_ALT_ESCAPE 1

#if KEYBOARD_ENTER_ALT_ESCAPE
                static bool is_ansi = false;
                static unsigned int alt_code = 0;
#endif

                /**
                 * @brief Scancode to ascii table
                 */
                static const uint8_t keycode2ascii[57][2] = {
                    {0, 0},                                               /* HID_KEY_NO_PRESS        */
                    {0, 0},                                               /* HID_KEY_ROLLOVER        */
                    {0, 0},                                               /* HID_KEY_POST_FAIL       */
                    {0, 0},                                               /* HID_KEY_ERROR_UNDEFINED */
                    {'a', 'A'},                                           /* HID_KEY_A               */
                    {'b', 'B'},                                           /* HID_KEY_B               */
                    {'c', 'C'},                                           /* HID_KEY_C               */
                    {'d', 'D'},                                           /* HID_KEY_D               */
                    {'e', 'E'},                                           /* HID_KEY_E               */
                    {'f', 'F'},                                           /* HID_KEY_F               */
                    {'g', 'G'},                                           /* HID_KEY_G               */
                    {'h', 'H'},                                           /* HID_KEY_H               */
                    {'i', 'I'},                                           /* HID_KEY_I               */
                    {'j', 'J'},                                           /* HID_KEY_J               */
                    {'k', 'K'},                                           /* HID_KEY_K               */
                    {'l', 'L'},                                           /* HID_KEY_L               */
                    {'m', 'M'},                                           /* HID_KEY_M               */
                    {'n', 'N'},                                           /* HID_KEY_N               */
                    {'o', 'O'},                                           /* HID_KEY_O               */
                    {'p', 'P'},                                           /* HID_KEY_P               */
                    {'q', 'Q'},                                           /* HID_KEY_Q               */
                    {'r', 'R'},                                           /* HID_KEY_R               */
                    {'s', 'S'},                                           /* HID_KEY_S               */
                    {'t', 'T'},                                           /* HID_KEY_T               */
                    {'u', 'U'},                                           /* HID_KEY_U               */
                    {'v', 'V'},                                           /* HID_KEY_V               */
                    {'w', 'W'},                                           /* HID_KEY_W               */
                    {'x', 'X'},                                           /* HID_KEY_X               */
                    {'y', 'Y'},                                           /* HID_KEY_Y               */
                    {'z', 'Z'},                                           /* HID_KEY_Z               */
                    {'1', '!'},                                           /* HID_KEY_1               */
                    {'2', '@'},                                           /* HID_KEY_2               */
                    {'3', '#'},                                           /* HID_KEY_3               */
                    {'4', '$'},                                           /* HID_KEY_4               */
                    {'5', '%'},                                           /* HID_KEY_5               */
                    {'6', '^'},                                           /* HID_KEY_6               */
                    {'7', '&'},                                           /* HID_KEY_7               */
                    {'8', '*'},                                           /* HID_KEY_8               */
                    {'9', '('},                                           /* HID_KEY_9               */
                    {'0', ')'},                                           /* HID_KEY_0               */
                    {KEYBOARD_ENTER_MAIN_CHAR, KEYBOARD_ENTER_MAIN_CHAR}, /* HID_KEY_ENTER           */
                    {0, 0},                                               /* HID_KEY_ESC             */
                    {'\b', 0},                                            /* HID_KEY_DEL             */
                    {0, 0},                                               /* HID_KEY_TAB             */
                    {' ', ' '},                                           /* HID_KEY_SPACE           */
                    {'-', '_'},                                           /* HID_KEY_MINUS           */
                    {'=', '+'},                                           /* HID_KEY_EQUAL           */
                    {'[', '{'},                                           /* HID_KEY_OPEN_BRACKET    */
                    {']', '}'},                                           /* HID_KEY_CLOSE_BRACKET   */
                    {'\\', '|'},                                          /* HID_KEY_BACK_SLASH      */
                    {'\\', '|'},
                    /* HID_KEY_SHARP           */ // HOTFIX: for NonUS Keyboards repeat HID_KEY_BACK_SLASH
                    {';', ':'},                   /* HID_KEY_COLON           */
                    {'\'', '"'},                  /* HID_KEY_QUOTE           */
                    {'`', '~'},                   /* HID_KEY_TILDE           */
                    {',', '<'},                   /* HID_KEY_LESS            */
                    {'.', '>'},                   /* HID_KEY_GREATER         */
                    {'/', '?'}                    /* HID_KEY_SLASH           */
                };

                /**
                 * @brief HID Keyboard modifier verification for capitalization application (right or left shift)
                 *
                 * @param[in] modifier
                 * @return true  Modifier was pressed (left or right shift)
                 * @return false Modifier was not pressed (left or right shift)
                 *
                 */
                static inline bool hid_keyboard_is_modifier_shift(uint8_t modifier)
                {
                    if (((modifier & HID_LEFT_SHIFT) == HID_LEFT_SHIFT) ||
                        ((modifier & HID_RIGHT_SHIFT) == HID_RIGHT_SHIFT))
                    {
                        return true;
                    }
                    return false;
                }

#if KEYBOARD_ENTER_ALT_ESCAPE
                /**
                 * @brief HID Keyboard modifier verification for capitalization application (right or left alt)
                 *
                 * @param[in] modifier
                 * @return true  Modifier was pressed (left or right alt)
                 * @return false Modifier was not pressed (left or right alt)
                 *
                 */
                static inline bool hid_keyboard_is_modifier_alt(uint8_t modifier)
                {
                    if (((modifier & HID_LEFT_ALT) == HID_LEFT_ALT) ||
                        ((modifier & HID_RIGHT_ALT) == HID_RIGHT_ALT))
                    {
                        return true;
                    }
                    return false;
                }

                /**
                 * @brief HID Keyboard alt code process(Called when ALT is pressed)
                 *
                 * @param[in] key_code Entered key value
                 * @return true  Key values that qualify for ALT escape processing
                 * @return false Key values that do not comply with ALT escape processing
                 *
                 */
                static inline bool hid_keyboard_alt_code_processing(uint8_t key_code)
                {
                    if ((key_code < HID_KEY_KEYPAD_1) || (key_code > HID_KEY_KEYPAD_0))
                    {
                        return false;
                    }
                    if (key_code == HID_KEY_KEYPAD_0)
                    {
                        if (alt_code == 0)
                        {
                            is_ansi = true;
                            return true;
                        }
                        /* Note: Since the keyboard code 0 of the numeric keypad is not keyboard code 1 minus 1, the
                         * conversion is performed here to facilitate subsequent calculations of the input numbers.
                         */
                        key_code = HID_KEY_KEYPAD_1 - 1;
                    }
                    alt_code = alt_code * 10 + (key_code - (HID_KEY_KEYPAD_1 - 1));
                    return true;
                }

                /**
                 * @brief HID Keyboard alt code process complete(Called when ALT is not pressed)
                 */
                static inline void hid_keyboard_alt_code_process_complete(Dispatcher<kchar> &dispatcher)
                {
                    if (alt_code > 0)
                    {
                        alt_code = alt_code & 0xff;
                        if (is_ansi || alt_code == 0)
                        {
                            unsigned char utf8_buffer[8] = {0};
                            size_t len = 0;
                            if (alt_code == 0)
                            {
                                alt_code = 0x100;
                            }
                            // ANSI is processed as UTF8
                            if (alt_code <= 0x7F)
                            {
                                utf8_buffer[0] = static_cast<unsigned char>(alt_code);
                                len = 1;
                            }
                            else
                            {
                                utf8_buffer[0] = static_cast<unsigned char>(0xC0 | ((alt_code >> 6) & 0x1F));
                                utf8_buffer[1] = static_cast<unsigned char>(0x80 | (alt_code & 0x3F));
                                len = 2;
                            }
                            for (size_t i = 0; i < len; i++)
                            {
                                dispatcher.dispatch(static_cast<kchar>(utf8_buffer[i]));
                            }
                        }
                        else
                        {
                            dispatcher.dispatch(static_cast<kchar>(alt_code));
                        }
                        alt_code = 0;
                    }
                    is_ansi = false;
                }
#endif

                /**
                 * @brief HID Keyboard get char symbol from key code
                 *
                 * @param[in] modifier  Keyboard modifier data
                 * @param[in] key_code  Keyboard key code
                 * @param[in] key_char  Pointer to key char data
                 *
                 * @return true  Key scancode converted successfully
                 * @return false Key scancode unknown
                 */
                static inline bool hid_keyboard_get_char(uint8_t modifier,
                                                         uint8_t key_code,
                                                         unsigned char *key_char)
                {
                    uint8_t mod = (hid_keyboard_is_modifier_shift(modifier)) ? 1 : 0;

#if KEYBOARD_ENTER_ALT_ESCAPE
                    if (hid_keyboard_is_modifier_alt(modifier))
                    {
                        // ALT modifier is still pressed
                        if (hid_keyboard_alt_code_processing(key_code))
                        {
                            // ALT code processed, no need to go further
                            return false;
                        }
                    }
#endif

                    if ((key_code >= HID_KEY_A) && (key_code <= HID_KEY_SLASH))
                    {
                        *key_char = keycode2ascii[key_code][mod];
                    }
                    else
                    {
                        // All other key pressed
                        return false;
                    }

                    return true;
                }

                int AsciiEngine::receive(const key_event_t &key_event)
                {
#if KEYBOARD_ENTER_ALT_ESCAPE
                    if (!hid_keyboard_is_modifier_alt(key_event.modifier)) {
                        hid_keyboard_alt_code_process_complete(kcharDispatcher);
                    }
#endif
                    if (key_event_t::key_state::KEY_STATE_PRESSED == key_event.state)
                    {
                        if(key_event.key_code == HID_KEY_UP) {
                            return frameKeyDispatcher.dispatch(EFrameKey::kUpArrow);
                        } else if(key_event.key_code == HID_KEY_DOWN) {
                            return frameKeyDispatcher.dispatch(EFrameKey::kDownArrow);
                        } else if(key_event.key_code == HID_KEY_LEFT) {
                            return frameKeyDispatcher.dispatch(EFrameKey::kLeftArrow);
                        } else if(key_event.key_code == HID_KEY_RIGHT) {
                            return frameKeyDispatcher.dispatch(EFrameKey::kRightArrow);
                        } else if(key_event.key_code == HID_KEY_ESC) {
                            return frameKeyDispatcher.dispatch(EFrameKey::kEscape);
                        }
                        unsigned char key_char = 0;
                        if (hid_keyboard_get_char(key_event.modifier,
                                                  key_event.key_code, &key_char))
                        {
                            kchar k = (kchar)key_char;
                            ESP_LOGI(TAG, "Char: %c", k);
                            return kcharDispatcher.dispatch(k);
                        }

                        ESP_LOGD(TAG, "unhandled key code %x mod %x", key_event.key_code, key_event.modifier);
                        return 1;
                    }

                    return 0;
                }

            }

            // -- generic --

            KeyEngine::KeyEngine() {}

            KeyEngine *
            KeyEngine::createInstance(Receiver<kchar> *adoptChar)
            {
                KeyEngine *engine = new ascii::AsciiEngine(); // TODO
                engine->kcharDispatcher.adopt(adoptChar);
                return engine;
            }

        }

    }
}