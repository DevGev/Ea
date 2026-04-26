#ifndef RENDER_H
#define RENDER_H

#include <util/util.h>
#include <util/term.h>
#include <document.h>
#include <stdint.h>

void display_line_number(editor_instance_t* editor, uint32_t l);
void display_document(editor_instance_t* editor, document_t* doc);
void display_info_line(editor_instance_t* editor, document_t* doc);

#endif
