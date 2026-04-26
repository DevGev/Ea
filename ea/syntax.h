#ifndef SYNTAX_H
#define SYNTAX_H

#include <completer.h>
#include <document.h>

typedef struct syntax_match {
    uint8_t type;
    uint8_t color_group;
    uint32_t value_hash;
} syntax_match_t;

typedef struct syntax_color {
    int r;
    int g;
    int b;
} syntax_color_t;

typedef struct syntax_engine {
    uint32_t keyword_count;
    syntax_color_t color_groups[100];
    syntax_match_t keywords[500];
    syntax_match_t functions;
    syntax_match_t quotes;
    syntax_match_t numbers;
    syntax_match_t comments;
} syntax_engine_t;

void init_syntax_engine(completion_instance_t* comp);
void compute_syntax(document_t* doc, completion_instance_t* comp);
void compute_syntax_line(line_t* line, completion_instance_t* comp, int* block_comment_open);
void color_group_to_rgb(int* r, int* g, int* b, int c);

uint32_t string_hash(const char* str);
uint32_t characters_hash(character_t* str, uint32_t size);

#endif
