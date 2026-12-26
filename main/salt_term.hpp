#ifndef _SALT_TERM
#define _SALT_TERM

#include "lvgl.h"

#include <memory>
namespace salt
{
    namespace term
    {
        typedef void (*term_recv_t)(const char * m, int len);

        /** internal stuff */
        class TermInnards;
        class SaltTerm
        {
        public:
            SaltTerm();
            ~SaltTerm();

            void set_callback(term_recv_t cb);

            void add_text(const char *buf);
            void input(char key);

            // called by the input_callback
            void input(lv_event_t *e);

            int create_widgets();

            // show or hide the onscreen kbd
            void set_on_screen(bool showOnscreen);
        private:
            void handle_enter();

            term_recv_t g_callback;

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

            /* internal stuff */
            TermInnards *g_innards;

        };

    }
}

#endif