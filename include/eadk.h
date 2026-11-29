#ifndef EADK_H
#define EADK_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EADK_SCREEN_WIDTH 320
#define EADK_SCREEN_HEIGHT 240

typedef uint16_t eadk_color_t;
typedef struct { uint16_t x, y; } eadk_point_t;
typedef struct { uint16_t x, y, width, height; } eadk_rect_t;
typedef uint64_t eadk_keyboard_state_t;
typedef enum {
  eadk_key_left=0, eadk_key_up=1, eadk_key_down=2, eadk_key_right=3,
  eadk_key_ok=4, eadk_key_back=5, eadk_key_shift=12, eadk_key_alpha=13,
  eadk_key_seven=30, eadk_key_eight=31, eadk_key_nine=32,
  eadk_key_four=36, eadk_key_five=37, eadk_key_six=38,
  eadk_key_one=42, eadk_key_two=43, eadk_key_three=44
} eadk_key_t;

static inline bool eadk_keyboard_key_down(eadk_keyboard_state_t state, eadk_key_t key) {
  return (state >> (uint8_t)key) & 1u;
}

eadk_keyboard_state_t eadk_keyboard_scan(void);
void eadk_display_push_rect_uniform(eadk_rect_t rect, eadk_color_t color);
void eadk_display_draw_string(const char *text, eadk_point_t point, bool large_font,
                              eadk_color_t text_color, eadk_color_t background_color);
void eadk_timing_msleep(uint32_t ms);
#endif
