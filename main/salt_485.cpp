#include "salt_485.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#define SALT_UART_TXD (CONFIG_EXAMPLE_UART_TXD)
#define SALT_UART_RXD (CONFIG_EXAMPLE_UART_RXD)
#define SALT_UART_RTS (UART_PIN_NO_CHANGE)
#define SALT_UART_CTS (UART_PIN_NO_CHANGE)

#define SALT_UART_PORT_NUM ((uart_port_t)CONFIG_EXAMPLE_UART_PORT_NUM)
#define SALT_UART_BAUD_RATE (CONFIG_EXAMPLE_UART_BAUD_RATE)
#define SALT_UART_TASK_STACK_SIZE 1024 * 6

#define SALT_UART_BUF_SIZE (1024)

static const char *TAG = "salt_485";

static SemaphoreHandle_t s_recv_mutex = nullptr;
static salt_485_recv_t s_recv_callback = nullptr;

static void set_recv_callback(salt_485_recv_t cb) {
    if (s_recv_mutex == nullptr) {
        return;
    }
    xSemaphoreTake(s_recv_mutex, portMAX_DELAY);
    s_recv_callback = cb;
    xSemaphoreGive(s_recv_mutex);
}

static salt_485_recv_t get_recv_callback(void) {
    salt_485_recv_t cb = nullptr;
    if (s_recv_mutex == nullptr) {
        return nullptr;
    }
    xSemaphoreTake(s_recv_mutex, portMAX_DELAY);
    cb = s_recv_callback;
    xSemaphoreGive(s_recv_mutex);
    return cb;
}

extern "C" {
static void uart_rx_task(void *arg) {
    (void)arg;

    uart_config_t uart_config = {};
    uart_config.baud_rate = SALT_UART_BAUD_RATE;
    uart_config.data_bits = UART_DATA_8_BITS;
    uart_config.parity = UART_PARITY_DISABLE;
    uart_config.stop_bits = UART_STOP_BITS_1;
    uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    uart_config.source_clk = UART_SCLK_DEFAULT;
    int intr_alloc_flags = 0;

#if CONFIG_UART_ISR_IN_IRAM
    intr_alloc_flags = ESP_INTR_FLAG_IRAM;
#endif

    esp_err_t err = uart_driver_install(SALT_UART_PORT_NUM, SALT_UART_BUF_SIZE * 2, 0, 0, NULL,
                                        intr_alloc_flags);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_driver_install failed: %s", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }
    err = uart_param_config(SALT_UART_PORT_NUM, &uart_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_param_config failed: %s", esp_err_to_name(err));
        uart_driver_delete(SALT_UART_PORT_NUM);
        vTaskDelete(NULL);
        return;
    }
    err = uart_set_pin(SALT_UART_PORT_NUM, SALT_UART_TXD, SALT_UART_RXD, SALT_UART_RTS,
                       SALT_UART_CTS);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_set_pin failed: %s", esp_err_to_name(err));
        uart_driver_delete(SALT_UART_PORT_NUM);
        vTaskDelete(NULL);
        return;
    }

    uint8_t *data = static_cast<uint8_t *>(malloc(SALT_UART_BUF_SIZE));
    if (data == NULL) {
        ESP_LOGE(TAG, "Failed to allocate UART buffer");
        uart_driver_delete(SALT_UART_PORT_NUM);
        vTaskDelete(NULL);
        return;
    }

    while (1) {
        int len = uart_read_bytes(SALT_UART_PORT_NUM, data, SALT_UART_BUF_SIZE - 1,
                                  20 / portTICK_PERIOD_MS);
        if (len > 0) {
            data[len] = '\0';
            ESP_LOGI(TAG, "Recv str: %s", (char *)data);
            salt_485_recv_t cb = get_recv_callback();
            if (cb != nullptr) {
                cb((const char *)data, len);
            }
        } else if (len < 0) {
            ESP_LOGW(TAG, "uart_read_bytes failed: %d", len);
        }
    }
}

void salt_485_send(const char *msg, int len) {
    if (msg == nullptr) {
        return;
    }
    if (len < 0) {
        len = static_cast<int>(::strlen(msg));
    }
    ESP_LOGI(TAG, "Send str: %.*s", len, msg);
    uart_write_bytes(SALT_UART_PORT_NUM, msg, len);
}
}

void salt_485_main(salt_485_recv_t cb) {
    if (s_recv_mutex == nullptr) {
        s_recv_mutex = xSemaphoreCreateMutex();
        if (s_recv_mutex == nullptr) {
            ESP_LOGE(TAG, "Failed to create UART recv mutex");
            return;
        }
    }
    set_recv_callback(cb);
    ESP_LOGI(TAG, "Creating UART RX task");
    BaseType_t ret =
        xTaskCreate(uart_rx_task, "uart_rx_task", SALT_UART_TASK_STACK_SIZE, NULL, 10, NULL);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create UART RX task");
    }
}
