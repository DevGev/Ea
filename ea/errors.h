#ifndef ERRORS_H
#define ERRORS_H

#include <util/util.h>

typedef struct error_message {
    char error[100];
    uint32_t line;
} error_message_t;

int compile_gcc(editor_instance_t* editor, error_message_t* e, int esiz, const char* file);

#endif
