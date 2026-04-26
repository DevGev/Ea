#ifndef SELECTION_H
#define SELECTION_H

#include <util/types.h>
#include <document.h>

uint8_t is_selected(int x, int y, int sx, int sy, int mx, int my);
uint8_t is_reverse_selection(int sy, int my);
void delete_selection(document_t* doc, int sx, int sy, int mx, int my, int* rx, int* ry, int so);

#endif
