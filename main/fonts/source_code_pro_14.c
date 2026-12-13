/*******************************************************************************
 * Size: 14 px
 * Bpp: 1
 * Opts: --bpp 1 --size 14 --no-compress --stride 1 --align 1 --font SourceCodePro[wght].ttf --range 32-127 --format lvgl -o source_code_pro_14.c
 ******************************************************************************/

#ifdef __has_include
    #if __has_include("lvgl.h")
        #ifndef LV_LVGL_H_INCLUDE_SIMPLE
            #define LV_LVGL_H_INCLUDE_SIMPLE
        #endif
    #endif
#endif

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif



#ifndef SOURCE_CODE_PRO_14
#define SOURCE_CODE_PRO_14 1
#endif

#if SOURCE_CODE_PRO_14

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0020 " " */
    0x0,

    /* U+0021 "!" */
    0xfd, 0x80,

    /* U+0022 "\"" */
    0x99, 0x99,

    /* U+0023 "#" */
    0x20, 0xa7, 0xd2, 0x4b, 0xf4, 0x94, 0x40,

    /* U+0024 "$" */
    0x20, 0xcc, 0xa0, 0x40, 0xc0, 0x81, 0xb, 0xc2,
    0x8,

    /* U+0025 "%" */
    0x60, 0x92, 0x94, 0x60, 0x6, 0x29, 0x49, 0x89,
    0x6,

    /* U+0026 "&" */
    0x30, 0x91, 0x43, 0x2, 0x1c, 0x65, 0x46, 0x7a,

    /* U+0027 "'" */
    0xf0,

    /* U+0028 "(" */
    0x24, 0x48, 0x88, 0x88, 0x84, 0x43,

    /* U+0029 ")" */
    0x44, 0x22, 0x11, 0x11, 0x22, 0x44,

    /* U+002A "*" */
    0x21, 0x2a, 0xe5, 0x48,

    /* U+002B "+" */
    0x21, 0x9, 0xf2, 0x10, 0x80,

    /* U+002C "," */
    0xc, 0xa0,

    /* U+002D "-" */
    0xfc,

    /* U+002E "." */
    0xc0,

    /* U+002F "/" */
    0x8, 0x84, 0x42, 0x11, 0x8, 0x44, 0x21, 0x0,
    0x0,

    /* U+0030 "0" */
    0x39, 0x8a, 0x14, 0x99, 0x30, 0x61, 0x42, 0x78,

    /* U+0031 "1" */
    0xe1, 0x8, 0x42, 0x10, 0x84, 0x70,

    /* U+0032 "2" */
    0x7a, 0x10, 0x41, 0x8, 0x42, 0x10, 0xf8,

    /* U+0033 "3" */
    0x78, 0x10, 0x42, 0x30, 0x20, 0x41, 0xf8,

    /* U+0034 "4" */
    0x4, 0x18, 0x51, 0x24, 0x5f, 0xc1, 0x2, 0x4,

    /* U+0035 "5" */
    0x78, 0x81, 0x3, 0xc0, 0x40, 0x40, 0x82, 0x78,

    /* U+0036 "6" */
    0x3c, 0x82, 0x4, 0xca, 0x50, 0x60, 0xc2, 0x78,

    /* U+0037 "7" */
    0x7c, 0x21, 0x4, 0x20, 0x82, 0x8, 0x20,

    /* U+0038 "8" */
    0x38, 0x89, 0x12, 0x47, 0x11, 0xa0, 0xc1, 0x7c,

    /* U+0039 "9" */
    0x79, 0xa, 0xc, 0x17, 0x20, 0x41, 0x2, 0x78,

    /* U+003A ":" */
    0xc6,

    /* U+003B ";" */
    0x48, 0x0, 0x99, 0x40,

    /* U+003C "<" */
    0x0, 0x89, 0x88, 0x20, 0xc1,

    /* U+003D "=" */
    0xfc, 0x0, 0x3f,

    /* U+003E ">" */
    0x6, 0x8, 0x20, 0x89, 0x90,

    /* U+003F "?" */
    0x70, 0x42, 0x22, 0x0, 0x4, 0x20,

    /* U+0040 "@" */
    0x18, 0xca, 0xc, 0x18, 0xf6, 0x68, 0xd1, 0x9f,
    0x1, 0x1, 0xc0,

    /* U+0041 "A" */
    0x10, 0x61, 0xc2, 0x44, 0x8f, 0x21, 0x42, 0x2,

    /* U+0042 "B" */
    0xfa, 0x18, 0x7e, 0x8a, 0x18, 0x62, 0xf8,

    /* U+0043 "C" */
    0x3c, 0x82, 0x4, 0x8, 0x10, 0x20, 0x21, 0x3c,

    /* U+0044 "D" */
    0xf9, 0xa, 0x14, 0x18, 0x30, 0x61, 0x42, 0xf8,

    /* U+0045 "E" */
    0xfa, 0x8, 0x3e, 0x82, 0x8, 0x20, 0xf8,

    /* U+0046 "F" */
    0xfa, 0x8, 0x20, 0xfa, 0x8, 0x20, 0x80,

    /* U+0047 "G" */
    0x3c, 0x82, 0x4, 0x8, 0xf0, 0x60, 0xa1, 0x3c,

    /* U+0048 "H" */
    0x86, 0x18, 0x7f, 0x86, 0x18, 0x61, 0x84,

    /* U+0049 "I" */
    0x71, 0x8, 0x42, 0x10, 0x84, 0x70,

    /* U+004A "J" */
    0x3c, 0x10, 0x41, 0x4, 0x10, 0x61, 0x78,

    /* U+004B "K" */
    0x85, 0x12, 0x45, 0xd, 0x12, 0x22, 0x42, 0x84,

    /* U+004C "L" */
    0x82, 0x8, 0x20, 0x82, 0x8, 0x20, 0xf8,

    /* U+004D "M" */
    0x83, 0x8f, 0x2e, 0x5a, 0xb6, 0x64, 0xc1, 0x82,

    /* U+004E "N" */
    0x87, 0x1c, 0x69, 0xa6, 0x59, 0x63, 0x84,

    /* U+004F "O" */
    0x38, 0x8a, 0x14, 0x18, 0x30, 0x61, 0x22, 0x38,

    /* U+0050 "P" */
    0xfa, 0x18, 0x62, 0xf2, 0x8, 0x20, 0x80,

    /* U+0051 "Q" */
    0x38, 0x8a, 0x14, 0x18, 0x30, 0x61, 0x22, 0x28,
    0x20, 0x38,

    /* U+0052 "R" */
    0xfa, 0x18, 0x62, 0xf2, 0x49, 0x22, 0x84,

    /* U+0053 "S" */
    0x7a, 0x8, 0x10, 0x30, 0x20, 0x41, 0xf8,

    /* U+0054 "T" */
    0x7c, 0x20, 0x40, 0x81, 0x2, 0x4, 0x8, 0x10,

    /* U+0055 "U" */
    0x86, 0x18, 0x61, 0x86, 0x18, 0x62, 0x78,

    /* U+0056 "V" */
    0x82, 0x18, 0x52, 0x49, 0x23, 0xc, 0x10,

    /* U+0057 "W" */
    0x80, 0x81, 0x89, 0x89, 0x9a, 0x66, 0x66, 0x26,
    0x22,

    /* U+0058 "X" */
    0x5, 0x24, 0x8c, 0x10, 0xc4, 0x92, 0x84,

    /* U+0059 "Y" */
    0x83, 0x9, 0x11, 0x43, 0x2, 0x4, 0x8, 0x10,

    /* U+005A "Z" */
    0x7c, 0x8, 0x20, 0x82, 0x4, 0x10, 0x40, 0xfc,

    /* U+005B "[" */
    0xe8, 0x88, 0x88, 0x88, 0x88, 0x88, 0xf0,

    /* U+005C "\\" */
    0x4, 0x21, 0x4, 0x20, 0x84, 0x20, 0x84, 0x20,
    0x80,

    /* U+005D "]" */
    0x71, 0x11, 0x11, 0x11, 0x11, 0x11, 0xf0,

    /* U+005E "^" */
    0x1, 0x19, 0x29, 0x0,

    /* U+005F "_" */
    0xfe,

    /* U+0060 "`" */
    0x24,

    /* U+0061 "a" */
    0x78, 0x10, 0x5f, 0x86, 0x17, 0xc0,

    /* U+0062 "b" */
    0x82, 0x8, 0x2e, 0xca, 0x18, 0x61, 0x8b, 0xc0,

    /* U+0063 "c" */
    0x3f, 0x8, 0x20, 0x82, 0x7, 0xc0,

    /* U+0064 "d" */
    0x4, 0x10, 0x4f, 0xc6, 0x18, 0x61, 0x85, 0xf0,

    /* U+0065 "e" */
    0x39, 0x8a, 0xf, 0xf8, 0x10, 0x1f, 0x0,

    /* U+0066 "f" */
    0xc, 0x60, 0x81, 0x7, 0x84, 0x8, 0x10, 0x20,
    0x40, 0x80,

    /* U+0067 "g" */
    0x7d, 0xa, 0x14, 0x4f, 0x10, 0x10, 0x5f, 0x82,
    0xf0,

    /* U+0068 "h" */
    0x82, 0x8, 0x2e, 0xc6, 0x18, 0x61, 0x86, 0x10,

    /* U+0069 "i" */
    0x20, 0x71, 0x11, 0x11, 0x10,

    /* U+006A "j" */
    0x10, 0xe, 0x10, 0x84, 0x21, 0x8, 0x43, 0xe0,

    /* U+006B "k" */
    0x82, 0x8, 0x22, 0x92, 0x8d, 0x22, 0x8a, 0x10,

    /* U+006C "l" */
    0x60, 0x82, 0x8, 0x20, 0x82, 0x8, 0x20, 0x70,

    /* U+006D "m" */
    0xed, 0x26, 0x4c, 0x99, 0x32, 0x64, 0x80,

    /* U+006E "n" */
    0xbb, 0x18, 0x61, 0x86, 0x18, 0x40,

    /* U+006F "o" */
    0x39, 0x8a, 0xc, 0x18, 0x30, 0x9e, 0x0,

    /* U+0070 "p" */
    0xbb, 0x28, 0x61, 0x86, 0x2d, 0x28, 0x82, 0x0,

    /* U+0071 "q" */
    0x3f, 0x18, 0x61, 0x86, 0x17, 0xc1, 0x4, 0x10,

    /* U+0072 "r" */
    0xb6, 0x21, 0x8, 0x42, 0x0,

    /* U+0073 "s" */
    0x7a, 0x8, 0x1c, 0xc, 0x17, 0x80,

    /* U+0074 "t" */
    0x20, 0x41, 0xe1, 0x2, 0x4, 0x8, 0x10, 0x1e,

    /* U+0075 "u" */
    0x86, 0x18, 0x61, 0x86, 0x17, 0xc0,

    /* U+0076 "v" */
    0x82, 0x18, 0x92, 0x48, 0xc1, 0x0,

    /* U+0077 "w" */
    0x88, 0x89, 0x99, 0x6a, 0x66, 0x66, 0x22,

    /* U+0078 "x" */
    0x85, 0x23, 0x4, 0x31, 0x20, 0x40,

    /* U+0079 "y" */
    0x81, 0x9, 0x22, 0x44, 0x86, 0x4, 0x10, 0x20,
    0x80,

    /* U+007A "z" */
    0x3c, 0x21, 0x8, 0x41, 0xf, 0x80,

    /* U+007B "{" */
    0x31, 0x8, 0x42, 0x13, 0x4, 0x21, 0x8, 0x40,
    0x80,

    /* U+007C "|" */
    0xff, 0xfe,

    /* U+007D "}" */
    0x41, 0x8, 0x42, 0x10, 0x64, 0x21, 0x8, 0x4c,
    0x0,

    /* U+007E "~" */
    0x62, 0x70
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 134, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1, .adv_w = 134, .box_w = 1, .box_h = 9, .ofs_x = 4, .ofs_y = 0},
    {.bitmap_index = 3, .adv_w = 134, .box_w = 4, .box_h = 4, .ofs_x = 2, .ofs_y = 6},
    {.bitmap_index = 5, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 12, .adv_w = 134, .box_w = 6, .box_h = 12, .ofs_x = 2, .ofs_y = -2},
    {.bitmap_index = 21, .adv_w = 134, .box_w = 8, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 30, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 38, .adv_w = 134, .box_w = 1, .box_h = 4, .ofs_x = 4, .ofs_y = 6},
    {.bitmap_index = 39, .adv_w = 134, .box_w = 4, .box_h = 12, .ofs_x = 3, .ofs_y = -2},
    {.bitmap_index = 45, .adv_w = 134, .box_w = 4, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 51, .adv_w = 134, .box_w = 5, .box_h = 6, .ofs_x = 2, .ofs_y = 2},
    {.bitmap_index = 55, .adv_w = 134, .box_w = 5, .box_h = 7, .ofs_x = 2, .ofs_y = 1},
    {.bitmap_index = 60, .adv_w = 134, .box_w = 3, .box_h = 5, .ofs_x = 2, .ofs_y = -3},
    {.bitmap_index = 62, .adv_w = 134, .box_w = 6, .box_h = 1, .ofs_x = 1, .ofs_y = 4},
    {.bitmap_index = 63, .adv_w = 134, .box_w = 1, .box_h = 2, .ofs_x = 4, .ofs_y = 0},
    {.bitmap_index = 64, .adv_w = 134, .box_w = 5, .box_h = 13, .ofs_x = 2, .ofs_y = -3},
    {.bitmap_index = 73, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 81, .adv_w = 134, .box_w = 5, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 87, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 94, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 101, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 109, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 117, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 125, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 132, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 140, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 148, .adv_w = 134, .box_w = 1, .box_h = 7, .ofs_x = 4, .ofs_y = 0},
    {.bitmap_index = 149, .adv_w = 134, .box_w = 3, .box_h = 10, .ofs_x = 3, .ofs_y = -3},
    {.bitmap_index = 153, .adv_w = 134, .box_w = 5, .box_h = 8, .ofs_x = 2, .ofs_y = 1},
    {.bitmap_index = 158, .adv_w = 134, .box_w = 6, .box_h = 4, .ofs_x = 1, .ofs_y = 3},
    {.bitmap_index = 161, .adv_w = 134, .box_w = 5, .box_h = 8, .ofs_x = 2, .ofs_y = 1},
    {.bitmap_index = 166, .adv_w = 134, .box_w = 5, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 172, .adv_w = 134, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 183, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 191, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 198, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 206, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 214, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 221, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 228, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 236, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 243, .adv_w = 134, .box_w = 5, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 249, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 256, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 264, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 271, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 279, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 294, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 301, .adv_w = 134, .box_w = 7, .box_h = 11, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 311, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 318, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 325, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 333, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 340, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 347, .adv_w = 134, .box_w = 8, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 356, .adv_w = 134, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 363, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 371, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 379, .adv_w = 134, .box_w = 4, .box_h = 13, .ofs_x = 3, .ofs_y = -3},
    {.bitmap_index = 386, .adv_w = 134, .box_w = 5, .box_h = 13, .ofs_x = 2, .ofs_y = -3},
    {.bitmap_index = 395, .adv_w = 134, .box_w = 4, .box_h = 13, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 402, .adv_w = 134, .box_w = 5, .box_h = 6, .ofs_x = 2, .ofs_y = 4},
    {.bitmap_index = 406, .adv_w = 134, .box_w = 7, .box_h = 1, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 407, .adv_w = 134, .box_w = 2, .box_h = 3, .ofs_x = 3, .ofs_y = 8},
    {.bitmap_index = 408, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 414, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 422, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 428, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 436, .adv_w = 134, .box_w = 7, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 443, .adv_w = 134, .box_w = 7, .box_h = 11, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 453, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 462, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 470, .adv_w = 134, .box_w = 4, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 475, .adv_w = 134, .box_w = 5, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 483, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 491, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 499, .adv_w = 134, .box_w = 7, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 506, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 512, .adv_w = 134, .box_w = 7, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 519, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 527, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 535, .adv_w = 134, .box_w = 5, .box_h = 7, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 540, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 546, .adv_w = 134, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 554, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 560, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 566, .adv_w = 134, .box_w = 8, .box_h = 7, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 573, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 579, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 588, .adv_w = 134, .box_w = 6, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 594, .adv_w = 134, .box_w = 5, .box_h = 13, .ofs_x = 2, .ofs_y = -3},
    {.bitmap_index = 603, .adv_w = 134, .box_w = 1, .box_h = 15, .ofs_x = 4, .ofs_y = -4},
    {.bitmap_index = 605, .adv_w = 134, .box_w = 5, .box_h = 13, .ofs_x = 2, .ofs_y = -3},
    {.bitmap_index = 614, .adv_w = 134, .box_w = 6, .box_h = 2, .ofs_x = 1, .ofs_y = 4}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/



/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif

};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t source_code_pro_14 = {
#else
lv_font_t source_code_pro_14 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 15,          /*The maximum line height required by the font*/
    .base_line = 4,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -1,
    .underline_thickness = 1,
#endif
    .static_bitmap = 0,
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if SOURCE_CODE_PRO_14*/
