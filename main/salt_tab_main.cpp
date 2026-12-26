#include "salt_tab_main.hpp"

#include <string.h>

#include "lvgl.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "salt_485.hpp"
#include "salt_term.hpp"
#include "salt_kbd.hpp"
#include "salt_key_engine.hpp"

static const char *TAG = "salt_tab";

static salt::term::SaltTerm t;
static salt::kbd::KeyboardDriver *kbd = nullptr;

/**
 * called when we receive data from the uart
 */
extern "C" void uart_recv(const char *msg, int len)
{
    if (msg == nullptr || len <= 0) {
        return;
    }
    if (esp_lv_adapter_lock(-1) == ESP_OK)
    {
        auto *txt = static_cast<char *>(::lv_malloc(static_cast<size_t>(len) + 1));
        if (txt != nullptr) {
            ::memcpy(txt, msg, static_cast<size_t>(len));
            txt[len] = '\0';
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

class SaltTermKeyHandler : public Receiver<kbd::kchar> {
    public:
        SaltTermKeyHandler(term::SaltTerm& t) : term(t) {}
        virtual int receive(const kbd::kchar &k) {
            term.input(static_cast<char>(k));
            return 0;
        }
    private:
        term::SaltTerm& term;
};

class SaltTermConnectHandler : public Receiver<kbd::HidEvent> {
    public:
        SaltTermConnectHandler(term::SaltTerm& t) : term(t) {}
        virtual int receive(const kbd::HidEvent &k) {
            if (k.proto == kbd::EProto::kKeyboard) {
                if (k.event == kbd::EProtoEvent::kConnected) {
                    if (kbdCount == 0) {
                        t.set_on_screen(false);
                    }
                    kbdCount++;
                    ESP_LOGI(TAG, "kbd connected: kbds %d", kbdCount);
                } else if (k.event == kbd::EProtoEvent::kDisconnected) {
                    if (kbdCount > 0) {
                        kbdCount--;
                    }
                    ESP_LOGI(TAG, "kbd disconnected: kbds %d", kbdCount);
                    if (kbdCount <= 0) {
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
        if (kbd->start() != 0) {
            ESP_LOGE(TAG, "kbd start failed");
        }
    } else {
        ESP_LOGE(TAG, "cant start null kbd");
    }

    t.add_text("Welcome to the Salt Tablet\n\n");

    salt_485_main(&uart_recv);

    // TODO: shutdown
    // if (kbd != nullptr) {
    //     kbd->stop();
    // }
}
