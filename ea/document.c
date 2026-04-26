#include <document.h>
#include <util/util.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <stdio.h>

static uint8_t raw_mode;
void document_raw_mode(uint8_t toggle)
{
    raw_mode = toggle;
}

uint8_t document_to_file(const char* name, document_t* doc)
{
    raw_mode = 0;
    if (doc->line_count == 0)
        return 1;

    int fd = open(name, O_CREAT | O_RDWR | O_TRUNC, 0666);
    for (int line = 0; line < doc->line_count; line++) {
        if (line)
            write(fd, "\n", 1);

        for (int i = 0; i < doc->lines[line].size; i++)
            write(fd, (char*)&doc->lines[line].buffer[i].c, 1);
    }

    close(fd);
    return 0;
}

uint8_t document_from_file(const char* name, file_t* file, document_t* doc)
{
    if (strlen(name) >= 1024)
        return 1;

    int ptr = (name[0] == '.' && name[1] == '/') ? 2 : 0;
    memcpy(doc->file_name, name + ptr, strlen(name) - ptr);
    file_extension(name, doc->extension, 25);

    doc->type = DOCUMENT_PLAIN;
    if ((strcmp(doc->extension, ".c") == 0)
         || (strcmp(doc->extension, ".cpp") == 0)
         || (strcmp(doc->extension, ".hpp") == 0)
         || (strcmp(doc->extension, ".h") == 0))
        doc->type = DOCUMENT_CPP;

    doc->size = file->size;
    doc->line_count = count_lines(file->buffer, file->size);
    doc->lines = (line_t*)malloc(sizeof(line_t) * doc->line_count);
    doc->undo_tree.cluster = 0;

    int current_line = 0;
    int next_line = find_line(file->buffer, 0, file->size);

    while (1) {
        if (current_line == doc->line_count)
            break;

        int line = next_line;
        next_line = find_line(file->buffer + line, 1, file->size - line) + line;
        int size = next_line - line - 1;

        doc->lines[current_line].size = size;
        doc->lines[current_line].buffer = (character_t*)malloc(sizeof(character_t) * size);
        for (int i = 0; i < size; i++) {
            doc->lines[current_line].buffer[i].c = file->buffer[line + i];
            doc->lines[current_line].buffer[i].color_group = 0;
            doc->lines[current_line].buffer[i].style_attr = 0;
        }
        current_line++;
    }

    return 0;
}

void destroy_document(document_t* doc)
{
    destroy_tree(&doc->undo_tree);
    for (uint32_t line = 0; line < doc->line_count; line++)
        free(doc->lines[line].buffer);
    free(doc->lines);
}

uint64_t document_checksum(document_t* doc)
{
    uint64_t checksum = doc->line_count;
    for (uint32_t line = 0; line < doc->line_count; line++)
        for (uint32_t i = 0; i < doc->lines[line].size; i++)
            checksum += doc->lines[line].buffer[i].c * (i % 10 + 1);
    return checksum;
}

void delete_line(document_t* doc, int* rx, int* ry, int l, uint8_t u)
{
    if (l == 0 || l >= doc->line_count)
        return;

    int s1 = doc->lines[l].size;
    int s2 = doc->lines[l - 1].size;
    doc->lines[l - 1].size = s1 + s2;
    doc->lines[l - 1].buffer = (character_t*)realloc(doc->lines[l - 1].buffer, (s1 + s2) * sizeof(character_t));

    memcpy(doc->lines[l - 1].buffer + s2, doc->lines[l].buffer, s1 * sizeof(character_t));
    if (doc->lines[l].size && doc->lines[l].buffer)
        free(doc->lines[l].buffer);

    for (int v = l; v < doc->line_count - 1; v++) {
        doc->lines[v].buffer = doc->lines[v + 1].buffer;
        doc->lines[v].size = doc->lines[v + 1].size;
    }

    doc->line_count = doc->line_count - 1;
    doc->lines = (line_t*)realloc(doc->lines, sizeof(line_t) * doc->line_count);

    if (u)
        action_append(&doc->undo_tree, ACTION_DELETE_LINE, doc->lines[l - 1].size - s1, l, 0, *rx, *ry);

    *ry = *ry - 1;
    *rx = doc->lines[l - 1].size - s1;
}

void insert_line(document_t* doc, int* rx, int* ry, int i, int l, uint8_t u)
{
    if (u)
        action_append(&doc->undo_tree, ACTION_INSERT_LINE, i, l, 0, *rx, *ry);

    int s = doc->lines[l].size;
    doc->lines = (line_t*)realloc(doc->lines, sizeof(line_t) * (doc->line_count + 1));

    for (int v = doc->line_count - 1; v != l - 1; v--) {
        doc->lines[v + 1].buffer = doc->lines[v].buffer;
        doc->lines[v + 1].size = doc->lines[v].size;
    }

    doc->lines[l].buffer = 0;
    doc->lines[l].size = 0;
    doc->line_count = doc->line_count + 1;

    if (i != 0) {
        doc->lines[l].buffer = (character_t*)malloc(sizeof(character_t) * i);
        doc->lines[l].size = i;

        int size = doc->lines[l + 1].size;
        doc->lines[l + 1].size = size - i;
        memcpy(doc->lines[l].buffer, doc->lines[l + 1].buffer, i * sizeof(character_t));
        memcpy(doc->lines[l + 1].buffer, doc->lines[l + 1].buffer + i, (size - i) * sizeof(character_t));
    }

    *ry = *ry + 1;
    *rx = 0;
}

void delete_char(document_t* doc, int* rx, int* ry, int i, int l, uint8_t u)
{
    character_t* line = doc->lines[l].buffer;
    int size = doc->lines[l].size;

    if (i == 0)
        return delete_line(doc, rx, ry, l, u);

    if (size == 0 || i > size)
        return;

    /* delete tab in one go */
    int iter = (size >= 4 + i && u && !raw_mode
        && line[i - 1].c == ' ' 
        && line[i - 2].c == ' ' 
        && line[i - 3].c == ' ' 
        && line[i - 4].c == ' '
    ) ? 4 : 1;

    int t = i;
    int x = i;
    char c = 0;

    for (int a = 0; a < iter; a++) {
        x -= a;
        if (a)
            i--;
        for (int v = 0; v < size; v++) {
            int off = (v >= i - 1) ? 1 : 0;
            if (v == i - 1)
                c = line[v].c;
            line[v] = line[v + off];
        }

        if (u)
            action_append(&doc->undo_tree, ACTION_DELETE_CHAR, i, l, c, *rx, *ry);

        doc->lines[l].size -= 1;
        t--;
    }

    *rx = x - 2 + iter;
}

void insert_char(document_t* doc, int* rx, int* ry, int i, int l, char c, uint8_t u)
{
    if (u)
        action_append(&doc->undo_tree, ACTION_INSERT_CHAR, i, l, c, *rx, *ry);

    character_t* line = doc->lines[l].buffer;
    int size = doc->lines[l].size;
    line = (character_t*)realloc(line, (size + 1) * sizeof(character_t));
    doc->lines[l].buffer = line;

    for (int v = size - 1; v != i - 1; v--)
        line[v + 1] = line[v];

    line[i].c = c;
    doc->lines[l].size = size + 1;
    *rx = *rx + 1;
}

void insert_tab(document_t* doc, int* rx, int* ry, int i, int l, uint8_t u)
{
    for (int x = 0; x < 4; x++) {
        insert_char(doc, rx, ry, i, l, ' ', u);
        i++;
    }
}

uint32_t find_next_word(document_t* doc, int offset, int l, int inc)
{
    character_t* line = doc->lines[l].buffer;
    int max = doc->lines[l].size;
    offset = clamp(offset, 0, max);

    while (isalpha((line + offset)[0].c)
           || isdigit((line + offset)[0].c)
           || (line + offset)[0].c == '_'
           || (line + offset)[0].c == '-') {
        offset += inc;
        if (offset >= max || offset < 0)
            break;
    }

    if (inc < 0) {
        for (uint8_t i = 0; i < 4; i++)
            if ((offset - i < 0) || (line + offset - i)[0].c != ' ')
                return clamp(offset, 0, max);
        return clamp(offset - 3, 0, max);
    } else {
        for (uint8_t i = 0; i < 4; i++)
            if ((offset + i - 1 >= max) || (line + offset + i - 1)[0].c != ' ')
                return clamp(offset, 0, max);
        return clamp(offset + 3, 0, max);
    }

    return offset;
}
