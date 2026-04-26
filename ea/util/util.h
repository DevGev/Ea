#ifndef UTIL_H
#define UTIL_H

#include <util/types.h>

#define EDITOR_MODE_MOVE 1
#define EDITOR_MODE_EDIT 2
#define EDITOR_MODE_SLICE 3

uint8_t count_places(int n);
int count_lines(const char* str, int max);
int clamp(int x, int min, int max);
int find_line(const char* str, int line, int max);
uint32_t string_hash(const char* str);
uint32_t characters_hash(character_t* str, uint32_t size);

#endif
