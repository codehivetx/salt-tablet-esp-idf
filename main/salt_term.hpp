#ifndef _SALT_TERM
#define _SALT_TERM

#include "lvgl.h"

namespace salt
{
    namespace term
    {

        class SaltTerm
        {
        public:
            SaltTerm();

            void add_text(const char *buf);

            // called by the input_callback
            void input(lv_event_t *e);

            int create_widgets();
        private:

            void handle_output(const char *cmd, size_t len);

            /* LVGL Column Container  */
            lv_obj_t *g_col;

            /* LVGL Text Area Widgets for Input and Output */
            lv_obj_t *g_input;
            lv_obj_t *g_output;

            /* LVGL Keyboard Widget for Terminal */
            lv_obj_t *g_kb;

            /* LVGL Font Style for Input and Output */
            lv_style_t g_terminal_style;
        };

    }
}

#endif