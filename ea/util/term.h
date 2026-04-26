#ifndef TERM_H
#define TERM_H

#include <stdio.h>
#include <stdint.h>

#define CURSTYPE_BLIKING_BLOCK 1
#define CURSTYPE_SOLID_BLOCK 2
#define CURSTYPE_BLIKING_UNDERLINE 3
#define CURSTYPE_STEADY_UNDERLINE 4
#define CURSTYPE_BLIKING_BAR 5
#define CURSTYPE_STEADY_BAR 6

#define CLEAR_LINE_ALL 2
#define CLEAR_LINE_CURS_TO_BEG 1
#define CLEAR_LINE_CURS_TO_END 0

void terminal_size(int* rows, int* cols);
void move_cursor(uint32_t x, uint32_t y);
void cursor_type(uint8_t type);
void color(uint16_t r, uint16_t g, uint16_t b);
void color_background(uint16_t r, uint16_t g, uint16_t b);
void color_background_revert();
void default_color_foreground(const char* hexc);
void default_color_background(const char* hexc);
void clear_current_line(int mode);
void toggle_bold(uint8_t toggle);
void print_spaces(uint32_t count);
void reset_all();
void clear();

void canonical_mode_on();
void canonical_mode_off();

#endif
