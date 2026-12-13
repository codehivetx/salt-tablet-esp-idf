#include "salt_tab_main.hpp"
#include "lvgl.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "salt_485.hpp"
#include "salt_term.hpp"
#include "salt_kbd.hpp"
#include "salt_key_engine.hpp"

static const char *TAG = "salt_tab";

// lv_obj_t *targForUpdate = nullptr;
salt::term::SaltTerm t;

salt::kbd::KeyboardDriver *kbd = nullptr;

// /** callback for the label */
// extern "C" void my_clicky_event(lv_event_t *e)
// {
//     lv_event_code_t code = lv_event_get_code(e);
//     lv_obj_t *btn = lv_event_get_target_obj(e);
//     if (code == LV_EVENT_CLICKED)
//     {
//         ESP_LOGI(TAG, "Clicky on the label");
//         static uint8_t cnt = 0;
//         /*Get the first child of the button which is the label and change its text*/
//         lv_obj_t *label = lv_obj_get_child(btn, 0);

//         salt_485_send("*", -1);

//         if (cnt < 20)
//         {
//             cnt++;
//             lv_label_set_text_fmt(label, "Button-click-me: %d", cnt);
//         }
//         else
//         {
//             lv_label_set_text_fmt(label, "That's enough: %d", cnt);
//         }
//     }
// }

/** 
 * called when we receive data from the uart
 */
extern "C" void uart_recv(const char *msg, int len)
{
    if (esp_lv_adapter_lock(-1) == ESP_OK)
    {
        auto *txt = ::lv_strndup(msg, len);
        if(txt != nullptr) {
            t.add_text(txt);
            lv_free(txt);
        }
        esp_lv_adapter_unlock();
    }
}

/**
 * called when user sends something from the terminal
 */
extern "C" void term_send(const char *msg, int len)
{
    salt_485_send(msg, len);
}

namespace salt
{
    // /** setup the initial screen */
    // void salt_tab_setup(void)
    // {
    //     // lv_obj_t *screen = lv_screen_active();
    //     // lv_obj_set_style_bg_color(screen, lv_color_hex(0x003a57), 0);
    //     // lv_obj_set_style_text_color(screen, lv_color_hex(0xffffff), 0);

    //     lv_obj_t *btn = lv_button_create(lv_screen_active());          /*Add a button the current screen*/
    //     lv_obj_set_pos(btn, 10, 10);                                   /*Set its position*/
    //     lv_obj_set_size(btn, 300, 50);                                 /*Set its size*/
    //     lv_obj_add_event_cb(btn, my_clicky_event, LV_EVENT_ALL, NULL); /*Assign a callback to the button*/
    //     lv_obj_t *label = lv_label_create(btn);                        /*Add a label to the button*/
    //     targForUpdate = label;
    //     lv_label_set_text(label, "Button-click me"); /*Set the labels text*/
    //     lv_obj_center(label);
    // }


class SaltTermKeyHandler : public Receiver<kbd::kchar> {
    public:
        SaltTermKeyHandler(term::SaltTerm& t) : term(t) {}
        virtual int receive(const kbd::kchar &k) {
            term.input(k);
            return 0;
        }
    private:
        term::SaltTerm& term;
};

class SaltTermConnectHandler : public Receiver<kbd::HidEvent> {
    public:
        SaltTermConnectHandler(term::SaltTerm& t) : term(t) {}
        virtual int receive(const kbd::HidEvent &k) {
            if(k.proto == kbd::EProto::kKeyboard) {
                if (k.event == kbd::EProtoEvent::kConnected) {
                    if(kbdCount == 0) {
                        t.set_on_screen(false);
                    }
                    kbdCount++;
                    ESP_LOGI(TAG, "kbd connected: kbds %d", kbdCount);
                }
                else if (k.event == kbd::EProtoEvent::kDisconnected)
                {
                    kbdCount--;
                    ESP_LOGI(TAG, "kbd disconnected: kbds %d", kbdCount);
                    if(kbdCount <= 0) {
                        t.set_on_screen(true);
                    }
                }
            }
            return 0;
        }
    private:
        int kbdCount = 0;
        term::SaltTerm& term;
};

}

/** main entrypoint from main.c */
extern "C" void salt_tab_main(void)
{
    kbd = salt::kbd::KeyboardDriver::getInstance();

    kbd->adopt(salt::kbd::engine::KeyEngine::createInstance(new salt::SaltTermKeyHandler(t)));
    // add listener for USB
    kbd->adopt(new salt::SaltTermConnectHandler(t));
    t.set_callback(&term_send);
    t.create_widgets();
    if (kbd != nullptr) {
        ESP_LOGI(TAG, "starting kbd");
        kbd->start();
    } else {
        ESP_LOGE(TAG, "cant start null kbd");

    }

    t.add_text("Welcome to the Salt Tablet\n\n");

    // salt_tab_setup();
    salt_485_main(&uart_recv);

    // TODO: shutdown
    // if (kbd != nullptr) {
    //     kbd->stop();
    // }
}
