#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

#define INT_MAX 2147483647
#define INT_MIN 2147483648

typedef struct editor_instance {
    int term_scroll_offset;
    int term_height;
    int term_width;
    uint32_t select_position_x;
    uint32_t select_position_y;
    uint32_t mouse_position_x;
    uint32_t mouse_position_y;
    uint8_t mode;

    uint64_t buffer_checksum;
    uint64_t file_checksum;

    int completion;
    int completion_selected;
    int completion_word_size;

    int compile_errors;
    char compile_command[1024];
    char compile_path[1024];
    char runtime_path[1024];
} editor_instance_t;

typedef struct undo_action {
    uint32_t line_number;
    uint32_t column;
    uint32_t cluster;
    int type;
    int rx;
    int ry;
    char c;
} undo_action_t;

typedef struct undo_tree {
    undo_action_t* actions;
    uint32_t action_count;
    uint32_t cluster;
} undo_tree_t;

/* TODO: Unicode support. */
typedef struct character {
    uint8_t style_attr;
    uint8_t color_group;
    char c;
} character_t;

typedef struct line {
    uint32_t size;
    character_t* buffer;
} line_t;

typedef struct document {
    uint32_t size;
    uint32_t line_count;
    int8_t type;
    char extension[25];
    char file_name[1024];
    line_t* lines;
    undo_tree_t undo_tree;
} document_t;

#endif
