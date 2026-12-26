/*
 * SPDX-FileCopyrightText: 2022-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

// Originally from https://github.com/espressif/esp-idf/blob/master/examples/peripherals/usb/host/hid/main/hid_host_example.c



#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "errno.h"
#include "driver/gpio.h"

#include "usb/hid_host.h"
#include "usb/hid_usage_keyboard.h"
#include "usb/hid_usage_mouse.h"

#include "salt_kbd.hpp"

namespace salt {
namespace kbd {

static const char *TAG = "salt_kbd";

constexpr auto USB_EVTS_STACK_SIZE = 4096;
constexpr auto USB_EVT_STACK_SIZE = 4096;

class EspKeyboardDriver : public KeyboardDriver {
public:
    int start() override;
    int stop() override;
    EspKeyboardDriver();
    // called by the event task
    int eventLoop();

    // called by callbacks. public here just for simplified linkage.
    void deviceCallback(hid_host_device_handle_t hid_device_handle,
                              const hid_host_driver_event_t event);

    void hid_host_device_event(hid_host_device_handle_t hid_device_handle,
                               const hid_host_driver_event_t event,
                               void *arg);
                               
    void hostInterface(hid_host_device_handle_t hid_device_handle,
                                 const hid_host_interface_event_t event);

    void usbLibTask();

    void hid_host_keyboard_report_callback(const uint8_t *const data, const int length);

private:
    void resetKeyboardState();

    QueueHandle_t app_event_queue = NULL;
    bool g_running = true;
    TaskHandle_t g_evtTask = nullptr;
    uint8_t prev_keys[HID_KEYBOARD_KEY_MAX] = {0};
};

extern "C"
{
    static void event_task(void *arg)
    {
        ((EspKeyboardDriver *)arg)->eventLoop();
    }
}

EspKeyboardDriver::EspKeyboardDriver() {
    ESP_LOGI(TAG, "constructed EspKeyboardDriver");

}

int EspKeyboardDriver::start() {
    ESP_LOGI(TAG, "Creating usb event loop task");
    BaseType_t ret = xTaskCreate(event_task, "usb_evt_loop", USB_EVT_STACK_SIZE, (void*)this, 2, &g_evtTask);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create usb event loop task");
        return 1;
    }

    return 0;
}

int EspKeyboardDriver::stop() {
    ESP_LOGI(TAG, "Requested loop to stop");
    g_running = false;

    return 0; // for now, always succeed
}


/**
 * @brief APP event group
 *
 * Application logic can be different. There is a one among other ways to distinguish the
 * event by application event group.
 * In this example we have two event groups:
 * APP_EVENT            - General event, which is APP_QUIT_PIN press event (Generally, it is IO0).
 * APP_EVENT_HID_HOST   - HID Host Driver event, such as device connection/disconnection or input report.
 */
typedef enum {
    APP_EVENT = 0,
    APP_EVENT_HID_HOST
} app_event_group_t;

/**
 * @brief APP event queue
 *
 * This event is used for delivering the HID Host event from callback to a task.
 */
typedef struct {
    app_event_group_t event_group;
    /* HID Host - Device related info */
    struct {
        hid_host_device_handle_t handle;
        hid_host_driver_event_t event;
        void *arg;
    } hid_host_device;
} app_event_queue_t;

/**
 * @brief HID Protocol string names
 */
static const char *hid_proto_name_str[] = {
    "NONE",
    "KEYBOARD",
    "MOUSE"
};


/**
 * @brief Makes new line depending on report output protocol type
 *
 * @param[in] proto Current protocol to output
 */
static void hid_print_new_device_report_header(hid_protocol_t proto)
{
    static hid_protocol_t prev_proto_output = (hid_protocol_t)-1;

    if (prev_proto_output != proto) {
        prev_proto_output = proto;
        printf("\r\n");
        if (proto == HID_PROTOCOL_MOUSE) {
            printf("Mouse\r\n");
        } else if (proto == HID_PROTOCOL_KEYBOARD) {
            printf("Keyboard\r\n");
        } else {
            printf("Generic\r\n");
        }
        fflush(stdout);
    }
}

/**
 * @brief Key buffer scan code search.
 *
 * @param[in] src       Pointer to source buffer where to search
 * @param[in] key       Key scancode to search
 * @param[in] length    Size of the source buffer
 */
static inline bool key_found(const uint8_t *const src,
                             uint8_t key,
                             unsigned int length)
{
    for (unsigned int i = 0; i < length; i++)
    {
        if (src[i] == key)
        {
            return true;
        }
    }
    return false;
}

void EspKeyboardDriver::resetKeyboardState()
{
    memset(prev_keys, 0, sizeof(prev_keys));
}

/**
 * @brief USB HID Host Keyboard Interface report callback handler
 *
 * @param[in] data    Pointer to input report data buffer
 * @param[in] length  Length of input report data buffer
 */
void EspKeyboardDriver::hid_host_keyboard_report_callback(const uint8_t *const data, const int length)
{
    hid_keyboard_input_report_boot_t *kb_report = (hid_keyboard_input_report_boot_t *)data;

    if (length < sizeof(hid_keyboard_input_report_boot_t)) {
        return;
    }

    key_event_t key_event = {};

    for (int i = 0; i < HID_KEYBOARD_KEY_MAX; i++) {

        // key has been released verification
        if (prev_keys[i] > HID_KEY_ERROR_UNDEFINED &&
                !key_found(kb_report->key, prev_keys[i], HID_KEYBOARD_KEY_MAX)) {
            key_event.key_code = prev_keys[i];
            key_event.modifier = kb_report->modifier.val;
            key_event.state = key_event_t::key_state::KEY_STATE_RELEASED;
            receiveKeyScan(key_event);
        }

        // key has been pressed verification
        if (kb_report->key[i] > HID_KEY_ERROR_UNDEFINED &&
                !key_found(prev_keys, kb_report->key[i], HID_KEYBOARD_KEY_MAX)) {
            key_event.key_code = kb_report->key[i];
            key_event.modifier = kb_report->modifier.val;
            key_event.state = key_event_t::key_state::KEY_STATE_PRESSED;
            receiveKeyScan(key_event);
        }
    }

    memcpy(prev_keys, &kb_report->key, HID_KEYBOARD_KEY_MAX);
}

/**
 * @brief USB HID Host Mouse Interface report callback handler
 *
 * @param[in] data    Pointer to input report data buffer
 * @param[in] length  Length of input report data buffer
 * 
 * TODO: still a static.
 */
static void hid_host_mouse_report_callback(const uint8_t *const data, const int length)
{
    hid_mouse_input_report_boot_t *mouse_report = (hid_mouse_input_report_boot_t *)data;

    if (length < sizeof(hid_mouse_input_report_boot_t)) {
        return;
    }

    static int x_pos = 0;
    static int y_pos = 0;

    // Calculate absolute position from displacement
    x_pos += mouse_report->x_displacement;
    y_pos += mouse_report->y_displacement;

    hid_print_new_device_report_header(HID_PROTOCOL_MOUSE);

    printf("X: %06d\tY: %06d\t|%c|%c|\r",
           x_pos, y_pos,
           (mouse_report->buttons.button1 ? 'o' : ' '),
           (mouse_report->buttons.button2 ? 'o' : ' '));
    fflush(stdout);
}

/**
 * @brief USB HID Host Generic Interface report callback handler
 *
 * 'generic' means anything else than mouse or keyboard
 *
 * @param[in] data    Pointer to input report data buffer
 * @param[in] length  Length of input report data buffer
 */
static void hid_host_generic_report_callback(const uint8_t *const data, const int length)
{
    hid_print_new_device_report_header(HID_PROTOCOL_NONE);
    for (int i = 0; i < length; i++) {
        printf("%02X", data[i]);
    }
    putchar('\r');
}

/**
 * @brief USB HID Host interface callback
 *
 * @param[in] hid_device_handle  HID Device handle
 * @param[in] event              HID Host interface event
 * @param[in] arg                Pointer to arguments, does not used
 */
extern "C" void hid_host_interface_callback(hid_host_device_handle_t hid_device_handle,
                                 const hid_host_interface_event_t event,
                                 void *arg)
{
    ((EspKeyboardDriver*)arg) -> hostInterface(hid_device_handle, event);

}

void EspKeyboardDriver::hostInterface(hid_host_device_handle_t hid_device_handle,
                                 const hid_host_interface_event_t event) {
    uint8_t data[64] = { 0 };
    size_t data_length = 0;
    hid_host_dev_params_t dev_params;
    esp_err_t err = hid_host_device_get_params(hid_device_handle, &dev_params);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get HID device params: %s", esp_err_to_name(err));
        return;
    }

    switch (event) {
    case HID_HOST_INTERFACE_EVENT_INPUT_REPORT:
        err = hid_host_device_get_raw_input_report_data(hid_device_handle,
                                                        data,
                                                        sizeof(data),
                                                        &data_length);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Failed to get HID input report: %s", esp_err_to_name(err));
            return;
        }

        if (HID_SUBCLASS_BOOT_INTERFACE == dev_params.sub_class) {
            if (HID_PROTOCOL_KEYBOARD == dev_params.proto) {
                hid_host_keyboard_report_callback(data, data_length);
            } else if (HID_PROTOCOL_MOUSE == dev_params.proto) {
                hid_host_mouse_report_callback(data, data_length);
            }
        } else {
            hid_host_generic_report_callback(data, data_length);
        }

        break;
    case HID_HOST_INTERFACE_EVENT_DISCONNECTED:
    {
        ESP_LOGI(TAG, "HID Device, protocol '%s' DISCONNECTED",
                 hid_proto_name_str[dev_params.proto]);
        err = hid_host_device_close(hid_device_handle);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Failed to close HID device: %s", esp_err_to_name(err));
        }
        if (dev_params.proto == HID_PROTOCOL_KEYBOARD) {
            resetKeyboardState();
        }
       const HidEvent e{
            .proto =  static_cast<EProto>(dev_params.proto),
            .event = kDisconnected
        };
        receiveHidEvent(e);
    }
        break;
    case HID_HOST_INTERFACE_EVENT_TRANSFER_ERROR:
        ESP_LOGW(TAG, "HID Device, protocol '%s' TRANSFER_ERROR",
                 hid_proto_name_str[dev_params.proto]);
        break;
    default:
        ESP_LOGW(TAG, "HID Device, protocol '%s' Unhandled event: %d (possibly suspend/resume)",
                 hid_proto_name_str[dev_params.proto],
                 event);
        break;
    }
}

/**
 * @brief USB HID Host Device event
 *
 * @param[in] hid_device_handle  HID Device handle
 * @param[in] event              HID Host Device event
 * @param[in] arg                Pointer to arguments, does not used
 */
void EspKeyboardDriver::hid_host_device_event(hid_host_device_handle_t hid_device_handle,
                           const hid_host_driver_event_t event,
                           void *arg)
{
    (void)arg;
    hid_host_dev_params_t dev_params;
    esp_err_t err = hid_host_device_get_params(hid_device_handle, &dev_params);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get HID device params: %s", esp_err_to_name(err));
        return;
    }

    switch (event) {
    case HID_HOST_DRIVER_EVENT_CONNECTED:
    {
        ESP_LOGI(TAG, "HID Device, protocol '%s' CONNECTED",
                 hid_proto_name_str[dev_params.proto]);

        const HidEvent e{
            .proto =  static_cast<EProto>(dev_params.proto),
            .event = kConnected
        };
        receiveHidEvent(e);


        const hid_host_device_config_t dev_config = {
            .callback = hid_host_interface_callback,
            .callback_arg = this
        };

        if (dev_params.proto != HID_PROTOCOL_NONE) {
            err = hid_host_device_open(hid_device_handle, &dev_config);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Failed to open HID device: %s", esp_err_to_name(err));
                return;
            }
            if (HID_SUBCLASS_BOOT_INTERFACE == dev_params.sub_class) {
                err = hid_class_request_set_protocol(hid_device_handle, HID_REPORT_PROTOCOL_BOOT);
                if (err != ESP_OK) {
                    ESP_LOGW(TAG, "Failed to set HID boot protocol: %s", esp_err_to_name(err));
                }
                if (HID_PROTOCOL_KEYBOARD == dev_params.proto) {
                    err = hid_class_request_set_idle(hid_device_handle, 0, 0);
                    if (err != ESP_OK) {
                        ESP_LOGW(TAG, "Failed to set HID idle: %s", esp_err_to_name(err));
                    }
                }
            }
            err = hid_host_device_start(hid_device_handle);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Failed to start HID device: %s", esp_err_to_name(err));
                hid_host_device_close(hid_device_handle);
                return;
            }
        }
    }
        break;
    default:
        break;
    }
}

/**
 * @brief Start USB Host install and handle common USB host library events while app pin not low
 *
 * @param[in] arg  Not used
 */
extern "C" void usb_lib_task(void *arg)
{
    ((EspKeyboardDriver*)arg) -> usbLibTask();
}

void EspKeyboardDriver::usbLibTask() {
    usb_host_config_t host_config = {};
    host_config.skip_phy_setup = false;
    host_config.intr_flags = ESP_INTR_FLAG_LOWMED;

    esp_err_t err = usb_host_install(&host_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "usb_host_install failed: %s", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }
    xTaskNotifyGive(g_evtTask); // notify the main event task

    while (true) {
        uint32_t event_flags;
        err = usb_host_lib_handle_events(portMAX_DELAY, &event_flags);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "usb_host_lib_handle_events failed: %s", esp_err_to_name(err));
            continue;
        }
        // In this example, there is only one client registered
        // So, once we deregister the client, this call must succeed with ESP_OK
        if (event_flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
            err = usb_host_device_free_all();
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "usb_host_device_free_all failed: %s", esp_err_to_name(err));
            }
            break;
        }
    }

    ESP_LOGI(TAG, "USB shutdown");
    // Clean up USB Host
    vTaskDelay(pdMS_TO_TICKS(10)); // Short delay to allow clients clean-up
    err = usb_host_uninstall();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "usb_host_uninstall failed: %s", esp_err_to_name(err));
    }
    vTaskDelete(NULL);
}

/**
 * @brief HID Host Device callback
 *
 * Puts new HID Device event to the queue
 *
 * @param[in] hid_device_handle HID Device handle
 * @param[in] event             HID Device event
 * @param[in] arg               EspKeyboardDriver
 */
extern "C" void hid_host_device_callback(hid_host_device_handle_t hid_device_handle,
                              const hid_host_driver_event_t event,
                              void *arg)
{
    ((EspKeyboardDriver*)arg) ->deviceCallback(hid_device_handle, event);
}

void EspKeyboardDriver::deviceCallback(hid_host_device_handle_t hid_device_handle,
                              const hid_host_driver_event_t event) {
    app_event_queue_t evt_queue = {};

    evt_queue.event_group = APP_EVENT_HID_HOST;
    // HID Host Device related info
    evt_queue.hid_host_device.handle = hid_device_handle;
    evt_queue.hid_host_device.event = event;
    evt_queue.hid_host_device.arg = (void *)this; // pass this so the cb can call back in

    if (app_event_queue) {
        if (xQueueSend(app_event_queue, &evt_queue, 0) != pdPASS) {
            ESP_LOGW(TAG, "Dropping HID host event (queue full)");
        }
    } else {
        ESP_LOGW(TAG, "Dropping HID host event (queue not ready)");
    }
}

int EspKeyboardDriver::eventLoop() {
    BaseType_t task_created;
    app_event_queue_t evt_queue;
    ESP_LOGI(TAG, "eventLoop");

    // Create queue before starting USB/HID callbacks that may enqueue events.
    app_event_queue = xQueueCreate(10, sizeof(app_event_queue_t));
    if (app_event_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create HID event queue");
        return 1;
    }

    /*
    * Create usb_lib_task to:
    * - initialize USB Host library
    * - Handle USB Host events while APP pin in in HIGH state
    */
    task_created = xTaskCreatePinnedToCore(usb_lib_task,
                                           "usb_events",
                                           USB_EVTS_STACK_SIZE,
                                           this,
                                           2, NULL, 0);
    if (task_created != pdTRUE) {
        ESP_LOGE(TAG, "Failed to create usb_events task");
        vQueueDelete(app_event_queue);
        app_event_queue = NULL;
        return 1;
    }

    // Wait for notification from usb_lib_task to proceed
    ulTaskNotifyTake(false, pdMS_TO_TICKS(1000));

    /*
    * HID host driver configuration
    * - create background task for handling low level event inside the HID driver
    * - provide the device callback to get new HID Device connection event
    */
    const hid_host_driver_config_t hid_host_driver_config = {
        .create_background_task = true,
        .task_priority = 5,
        .stack_size = 4096,
        .core_id = 0,
        .callback = hid_host_device_callback,
        .callback_arg = this
    };

    esp_err_t err = hid_host_install(&hid_host_driver_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "hid_host_install failed: %s", esp_err_to_name(err));
        vQueueDelete(app_event_queue);
        app_event_queue = NULL;
        return 1;
    }

    ESP_LOGI(TAG, "Waiting for HID Device to be connected");

    while (g_running) {
        // Wait queue
        if (xQueueReceive(app_event_queue, &evt_queue, portMAX_DELAY)) {
            if (APP_EVENT_HID_HOST ==  evt_queue.event_group) {
                hid_host_device_event(evt_queue.hid_host_device.handle,
                                      evt_queue.hid_host_device.event,
                                      evt_queue.hid_host_device.arg);
            }
        }
    }

    // shutdown warning
    {
        usb_host_lib_info_t lib_info;
        err = usb_host_lib_info(&lib_info);
        if (err == ESP_OK && lib_info.num_devices != 0)
        {
            ESP_LOGW(TAG, "Shutting down with devices still plugged in.");
            // Keep polling
        } else if (err != ESP_OK) {
            ESP_LOGW(TAG, "usb_host_lib_info failed: %s", esp_err_to_name(err));
        }
    }

    // shutdown
    ESP_LOGI(TAG, "HID Driver uninstall");
    err = hid_host_uninstall();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "hid_host_uninstall failed: %s", esp_err_to_name(err));
    }
    // gpio_isr_handler_remove(APP_QUIT_PIN);
    xQueueReset(app_event_queue);
    vQueueDelete(app_event_queue);
    app_event_queue = NULL;
    return 0; // ok for now
}

// AbstractKeyboardDriver --------------------------------------------
class EspKeyboardDriver;

KeyboardDriver::KeyboardDriver() {
    
}

KeyboardDriver::~KeyboardDriver() {}

KeyboardDriver *KeyboardDriver::getInstance() {
    return new EspKeyboardDriver();
}

int KeyboardDriver::receiveKeyScan(const key_event_t& e) {
    // ESP_LOGI(TAG, "key scan: code %x upness %d\n", e.key_code, e.state);
    return scanReceiver.dispatch(e);
}

int KeyboardDriver::receiveHidEvent(const HidEvent& e) {
    return hidReceiver.dispatch(e);
}

void KeyboardDriver::adopt(Receiver<key_event_t> *adoptReceiver) {
    scanReceiver.adopt(adoptReceiver);
}

void KeyboardDriver::adopt(Receiver<HidEvent> *adoptReceiver) {
    hidReceiver.adopt(adoptReceiver);
}

}
}
