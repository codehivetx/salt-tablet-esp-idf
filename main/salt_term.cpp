/****************************************************************************
 * Originally from https://github.com/lupyuen/lvglterm
 *  by Lup Yuen Lee @lupyuen
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

/* Reference:
 * "NuttX RTOS for PinePhone: LVGL Terminal for NSH Shell"
 * https://lupyuen.github.io/articles/terminal
 */

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "salt_term.hpp"
// for lock
#include "esp_lv_adapter.h"

#include <string.h>

#include "fonts/source_code_pro.h"

#include <ghostty/vt.h>
#include "esp_log.h"


static const char *TAG = "salt_term";

// TODO: fix
#define DEBUGASSERT(x)
#define OK 0

namespace salt
{
  namespace term
  {

    class TermInnards {
      public:
       TermInnards() :
       terminal(), createStatus(GHOSTTY_SUCCESS) {
         createStatus = ghostty_terminal_new(NULL, &terminal, 80, 24);
         if (createStatus == GHOSTTY_SUCCESS) {
          ESP_LOGI(TAG, "Ghostty new'd");
         } else {
          ESP_LOGE(TAG, "Err constructing ghostty");
         }
       }
       ~TermInnards() {
        if (createStatus == GHOSTTY_SUCCESS) {
          ESP_LOGI(TAG, "Ghostty free'd");
          ghostty_terminal_free(terminal);
        } // else: not alloc'd
       }

       public:
        // public for now
         GhosttyTerminal terminal;
         GhosttyResult createStatus;
    };

    /****************************************************************************
     * Name: remove_escape_codes
     *
     * Description:
     *   Remove ANSI Escape Codes from the string. Assumes that buf[len] is 0.
     *
     * Input Parameters:
     *   buf - String to be processed
     *   len - Length of string
     *
     * Returned Value:
     *   None
     *
     ****************************************************************************/

    static void remove_escape_codes(char *buf, int len)
    {
      int i = 0;
      int out = 0;

      while (i < len)
      {
        unsigned char c = static_cast<unsigned char>(buf[i]);
        if (c == 0x1b && i + 1 < len)
        {
          unsigned char next = static_cast<unsigned char>(buf[i + 1]);
          if (next == '[')
          {
            /* CSI: ESC [ ... <final byte 0x40-0x7E> */
            i += 2;
            while (i < len)
            {
              unsigned char ch = static_cast<unsigned char>(buf[i++]);
              if (ch >= 0x40 && ch <= 0x7e)
              {
                break;
              }
            }
            continue;
          }

          if (next == ']')
          {
            /* OSC: ESC ] ... (BEL or ESC \) */
            i += 2;
            while (i < len)
            {
              unsigned char ch = static_cast<unsigned char>(buf[i]);
              if (ch == 0x07)
              {
                i++;
                break;
              }
              if (ch == 0x1b && i + 1 < len && buf[i + 1] == '\\')
              {
                i += 2;
                break;
              }
              i++;
            }
            continue;
          }

          /* Other ESC sequence: drop ESC and the next byte if present. */
          i += 2;
          continue;
        }

        buf[out++] = static_cast<char>(c);
        i++;
      }

      buf[out] = '\0';
    }

    SaltTerm::SaltTerm()
        : g_callback(nullptr),
          g_col(nullptr),
          g_input(nullptr),
          g_output(nullptr),
          g_kb(nullptr),
          g_terminal_style(),
          g_innards(new TermInnards())
    {
      assert(g_innards->createStatus == GHOSTTY_SUCCESS);
    }

    SaltTerm::~SaltTerm() {
      delete g_innards;
      g_innards = nullptr;
    }

    /****************************************************************************
     * Name: input_callback
     *
     * Description:
     *   Callback Function for NSH Input Text Area. If Enter Key was pressed,
     *   send the NSH Input Command to NSH stdin.
     *
     * Input Parameters:
     *   e - LVGL Event for the callback
     *
     * Returned Value:
     *   None
     *
     ****************************************************************************/

    static void input_callback(lv_event_t *e)
    {
      auto *user_data = lv_event_get_user_data(e);
      SaltTerm *me = reinterpret_cast<SaltTerm *>(user_data);
      me->input(e);
    }

    void SaltTerm::handle_enter()
    {
      /* Read the NSH Input */

      const char *cmd;
      DEBUGASSERT(g_input != NULL);
      cmd = lv_textarea_get_text(g_input);
      if (cmd == NULL || cmd[0] == 0)
      {
        return;
      }

      /* Send the Command to NSH stdin */

      handle_output(cmd, ::strlen(cmd));

      /* Erase the NSH Input */

      lv_textarea_set_text(g_input, "");
    }

    void SaltTerm::input(char c) {
      ghostty_terminal_vt_write(g_innards->terminal, (const uint8_t*)&c, 1);

      // // lock to serialize the text input
      // // TODO: instead, use an RTOS queue, <https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/02-Queues-mutexes-and-semaphores/01-Queues>
      // if (esp_lv_adapter_lock(-1) != ESP_OK) return;

      // // if(c == '\r') {
      // //   handle_enter();
      // // } else if(c == '\b') {
      // //   // handle_backspace(); // TODO: 
      // //   lv_textarea_delete_char(g_input);
      // // } else {
      // //   lv_textarea_add_char(g_input, c);
      // // }
      // esp_lv_adapter_unlock();
    }

    void SaltTerm::input(lv_event_t *e)
    {
      /* Decode the LVGL Event */

      const lv_event_code_t code = lv_event_get_code(e);

      /* If NSH Input Text Area has changed, get the Key Pressed */

      if (code == LV_EVENT_VALUE_CHANGED)
      {
        /* Get the Button Index of the Keyboard Button Pressed */

        const uint16_t id = lv_keyboard_get_selected_btn(g_kb);

        /* Get the Text of the Keyboard Button */

        const char *key = lv_keyboard_get_btn_text(g_kb, id);
        if (key == NULL)
        {
          return;
        }

        /* If Key Pressed is Enter, send the Command to NSH stdin */

        if (key[0] == 0xef && key[1] == 0xa2 && key[2] == 0xa2)
        {
          handle_enter();
        }
      }
    }

    void SaltTerm::set_on_screen(bool isOnScreen) {
      // hide the kb
      if (esp_lv_adapter_lock(-1) != ESP_OK) return;
      lv_obj_set_hidden(g_kb, !isOnScreen);
      esp_lv_adapter_unlock();
    }

    /****************************************************************************
     * Name: create_widgets
     *
     * Description:
     *   Create the LVGL Widgets for LVGL Terminal.
     *
     * Input Parameters:
     *   None
     *
     * Returned Value:
     *   Zero (OK) on success; a negated errno value is returned on any failure.
     *
     ****************************************************************************/

    int SaltTerm::create_widgets(void)
    {
      /* Set the Font Style for NSH Input and Output to a Monospaced Font */

      lv_style_init(&g_terminal_style);
      lv_style_set_text_font(&g_terminal_style, &source_code_pro_14);
      /* Create an LVGL Container with Column Flex Direction */

      g_col = lv_obj_create(lv_screen_active());
      DEBUGASSERT(g_col != NULL);
      lv_obj_set_size(g_col, LV_PCT(100), LV_PCT(100));
      lv_obj_set_flex_flow(g_col, LV_FLEX_FLOW_COLUMN);
      lv_obj_set_style_pad_all(g_col, 0, 0); /* No padding */

      /* Create an LVGL Text Area Widget for NSH Output */

      g_output = lv_textarea_create(g_col);
      DEBUGASSERT(g_output != NULL);
      lv_obj_add_style(g_output, &g_terminal_style, 0);
      lv_obj_set_width(g_output, LV_PCT(100));
      lv_obj_set_flex_grow(g_output, 1); /* Fill the column */

      /* Create an LVGL Text Area Widget for NSH Input */

      g_input = lv_textarea_create(g_col);
      DEBUGASSERT(g_input != NULL);
      lv_obj_add_style(g_input, &g_terminal_style, 0);
      lv_obj_set_size(g_input, LV_PCT(100), LV_SIZE_CONTENT);

      /* Create an LVGL Keyboard Widget */

      g_kb = lv_keyboard_create(g_col);
      DEBUGASSERT(g_kb != NULL);
      lv_obj_set_style_pad_all(g_kb, 0, 0); /* No padding */

      /* Register the Callback Function for NSH Input */

      lv_obj_add_event_cb(g_input, input_callback, LV_EVENT_ALL, this);

      /* Set the Keyboard to populate the NSH Input Text Area */

      lv_keyboard_set_textarea(g_kb, g_input);

      return OK;
    }

    void SaltTerm::add_text(const char *buf)
    {
      if (buf == nullptr || g_output == nullptr)
      {
        return;
      }

      const size_t len = ::strlen(buf);
      constexpr size_t max_len = 1024;
      char *chunk = static_cast<char *>(lv_malloc(max_len + 1));
      if (chunk == nullptr)
      {
        return;
      }

      for (size_t offset = 0; offset < len; offset += max_len)
      {
        size_t n = len - offset;
        if (n > max_len)
        {
          n = max_len;
        }
        ::memcpy(chunk, buf + offset, n);
        chunk[n] = '\0';
        remove_escape_codes(chunk, ::strlen(chunk));
        if (chunk[0] != '\0')
        {
          lv_textarea_add_text(g_output, chunk);
        }
      }

      lv_free(chunk);
    }

    void SaltTerm::handle_output(const char *cmd, size_t len)
    {
      if (g_callback != nullptr)
      {
        (*g_callback)(cmd, len);
        const char enter[] = "\n\0";
        (*g_callback)(enter, 1);
      }
      else
      {
        add_text("No callback: ");
        add_text(cmd);
      }
    }

    void SaltTerm::set_callback(term_recv_t cb)
    {
      g_callback = cb;
    }
  }
}
