#include <syntax.h>
#include <conf/csyntax.h>
#include <util/util.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

syntax_engine_t g_syntax_engine;

void reset_style(character_t* c, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) {
        (c + i)->color_group = 0;
        (c + i)->style_attr = 0; 
    }
}

void apply_style_color(character_t* c, uint32_t size, uint8_t cg)
{
    for (uint32_t i = 0; i < size; i++)
        (c + i)->color_group = cg;
}

void apply_style_match(character_t* c, uint32_t size, syntax_match_t* m)
{
    for (uint32_t i = 0; i < size; i++) {
        (c + i)->color_group = m->color_group;
        (c + i)->style_attr = 0; 
    }
}

int match_keyword(character_t* str, uint32_t size)
{
    uint32_t hash = characters_hash(str, size);
    for (uint32_t i = 0; i < g_syntax_engine.keyword_count; i++)
        if (g_syntax_engine.keywords[i].value_hash == hash)
            return i;
    return -1;
}

uint8_t match_number(character_t* str, uint32_t size)
{
    uint32_t i = (str[0].c == '-' && size > 1) ? 1 : 0;
    uint8_t is_hex = (str[0].c == '0' && str[1].c == 'x' && size > 2);
    if (is_hex)
        i = 2;

    for (; i < size; i++) {
        uint8_t h1 = ((str + i)->c > 102 || (str + i)->c < 97);
        uint8_t h2 = ((str + i)->c > 70 || (str + i)->c < 65);
        if (!isdigit((str + i)->c))
            if (!is_hex || (h1 && h2))
                return 0;
    }
    return 1;
}

void match_word(character_t* chars, uint32_t size)
{
    if (match_number(chars, size))
        return apply_style_match(chars, size, &g_syntax_engine.numbers);
    int match = match_keyword(chars, size);
    if (match >= 0)
        return apply_style_match(chars, size, &g_syntax_engine.keywords[match]);
}

void compute_syntax(document_t* doc, completion_instance_t* comp)
{
    int block_comment_open = 0;
    for (uint32_t i = 0; i < doc->line_count; i++)
        compute_syntax_line(&doc->lines[i], comp, &block_comment_open);
}

void compute_syntax_line(line_t* line, completion_instance_t* comp, int* block_comment_open)
{
    if (line->size == 0)
        return;

    reset_style(line->buffer, line->size);
    if (line->buffer[0].c == '#')
        apply_style_color(line->buffer, line->size, 8);

    uint8_t comment_open = 0;
    uint8_t quote_open = 0;
    int ptr = 0;

    for (uint32_t i = 0; i < line->size - 1; i++) {
        int z = i + 1;
        char next = line->buffer[z].c;
        uint8_t delim_char = (
           (next == '>' && line->buffer[z - 1].c == '-') ||
           (next == ' ') ||
           (next == '(') ||
           (next == ')') ||
           (next == ';') ||
           (next == '[') ||
           (next == ']') ||
           (next == ',') ||
           (next == '.') ||
           (next == '*') ||
           (next == '&')
        );

        if (line->buffer[i].c == '/' && next == '/' && !(*block_comment_open))
            comment_open = 1;
        if (line->buffer[i].c == '/' && next == '*')
            *block_comment_open = 1;
        if (line->buffer[i].c == '*' && next == '/')
            *block_comment_open = 0;
        if (line->buffer[i].c == '"' && next != '\'')
            quote_open = !quote_open;

        if (comment_open || *block_comment_open)
            apply_style_match(line->buffer + i, 2, &g_syntax_engine.comments);
        else if (quote_open)
            apply_style_match(line->buffer + i, 2, &g_syntax_engine.quotes);

        else if (delim_char || z == line->size - 1) {
            int size = z - ptr;
            if (!delim_char)
                size++;

            char word[50];
            if (size > 2 && size < sizeof(word) - 1 && comp) {
                for (int u = 0; u < size; u++)
                    word[u] = (line->buffer + ptr + u)[0].c;
                word[size] = 0;
                completion_add_word(comp, word);
            }

            if ((line->buffer + ptr)[0].c == '\'' && (line->buffer + ptr + size - 1)[0].c == '\'')
                apply_style_match(line->buffer + ptr, size, &g_syntax_engine.quotes);
            else if (next == '(')
                apply_style_match(line->buffer + ptr, size, &g_syntax_engine.functions);

            if (ptr == 0 && line->size > 1)
                match_word(line->buffer + ptr + 1, size - 1);
            match_word(line->buffer + ptr, size);
            ptr = z + 1;
        }
    }
}

void color_group_to_rgb(int* r, int* g, int* b, int c)
{
    *r = g_syntax_engine.color_groups[c].r;
    *g = g_syntax_engine.color_groups[c].g;
    *b = g_syntax_engine.color_groups[c].b;
}

void init_syntax_matches(completion_instance_t* comp)
{
    char* line = strtok(g_syntax_engine_code_c, "\n ");
    int attr = 0;
    syntax_match_t match;
    g_syntax_engine.functions.color_group = 0;
    g_syntax_engine.quotes.color_group = 0;
    g_syntax_engine.numbers.color_group = 0;

    while (line != NULL) {
        if (attr == 0) {
            match.type = atoi(line);
        }
        else if (attr == 1) {
            match.color_group = atoi(line);
        }
        else if (attr == 2) {
            if (match.type == 0) {
                match.value_hash = string_hash(line);
                if (comp)
                    completion_add_word(comp, line);
            }
        }

        attr++;
        if (attr == 3) {
            if (match.type == 0) {
                g_syntax_engine.keywords[g_syntax_engine.keyword_count] = match;
                g_syntax_engine.keyword_count++;
            }

            else if (match.type == 1)
                g_syntax_engine.numbers = match;
            else if (match.type == 2)
                g_syntax_engine.functions = match;
            else if (match.type == 3)
                g_syntax_engine.quotes = match;
            else if (match.type == 4)
                g_syntax_engine.comments = match;
            attr = 0;
        }

        line = strtok(NULL, "\n ");
    }
}

void init_syntax_theme()
{
    char* line = strtok(g_default_syntax_theme, "\n ");
    int attr = 0;
    int i = 0;

    while (line != NULL) {
        if (attr == 0)
            i = atoi(line);
        else if (attr == 1)
            g_syntax_engine.color_groups[i].r = atoi(line);
        else if (attr == 2)
            g_syntax_engine.color_groups[i].g = atoi(line);
        else if (attr == 3)
            g_syntax_engine.color_groups[i].b = atoi(line);

        attr++;
        if (attr == 4)
            attr = 0;
        line = strtok(NULL, "\n ");
    }
}

void init_syntax_engine(completion_instance_t* comp)
{
    init_syntax_theme();
    init_syntax_matches(comp);
}
