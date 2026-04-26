#ifndef EDITOR_H 
#define EDITOR_H

#include <util/util.h>
#include <stdint.h>
#include <stdbool.h>

void editor_cursor_position(int x, int y, bool can_scroll);
int editor_edit_file(const char* name);

#endif
