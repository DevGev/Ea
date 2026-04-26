#include <editor.h>
#include <util/file.h>
#include <util/term.h>
#include <util/util.h>
#include <completer.h>
#include <selection.h>
#include <document.h>
#include <errors.h>
#include <render.h>
#include <syntax.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <memory.h>
#include <ctype.h>
#include <stdio.h>
#include <fcntl.h>

completion_instance_t g_completer;
editor_instance_t g_editor_instance;
document_t g_document;

void editor_cursor_position(int x, int y, bool can_scroll)
{
    int line_count = clamp(g_document.line_count, 0, g_editor_instance.term_height);
    int h = g_editor_instance.term_height - 1;
    int z = (g_editor_instance.term_scroll_offset + h) - g_document.line_count;

    if (x < 0 || z + y >= h)
        return;

    if (y < 0) {
        if (!can_scroll)
            return;
        if (g_editor_instance.term_scroll_offset + y >= 0)
            g_editor_instance.term_scroll_offset += y;
        display_document(&g_editor_instance, &g_document);
        y = 0;
    }

    else if (y >= line_count - 1) {
        if (!can_scroll)
            return;
        if (g_editor_instance.term_scroll_offset + y > g_document.line_count - 1)
            return;
        if (g_editor_instance.term_scroll_offset + y >= h) {
            int d = y - h + 1;
            g_editor_instance.term_scroll_offset += d;
            display_document(&g_editor_instance, &g_document);
            y -= d;
        }
    }

    x = clamp(x, 0, g_document.lines[y + g_editor_instance.term_scroll_offset].size);
    y = clamp(y, 0, h - 1);
    g_editor_instance.mouse_position_x = x;
    g_editor_instance.mouse_position_y = y;
    move_cursor(x + 6, y + 1);
}

void editor_load_config(FILE* file)
{
    char buffer[1024];
    int line = 0;
    while (fgets(buffer, sizeof(buffer), file)) {
        if (line == 0) {
            strcpy(g_editor_instance.compile_command, buffer);
            int size = strlen(g_editor_instance.compile_command);
            strcpy(g_editor_instance.compile_command + size - 1, " 2>&1");
        }
        line++;
    }
}

void editor_save_document()
{
    document_to_file(g_document.file_name, &g_document);
    g_editor_instance.buffer_checksum = document_checksum(&g_document);
    g_editor_instance.file_checksum = g_editor_instance.buffer_checksum;
}

void editor_top()
{
    g_editor_instance.term_scroll_offset = 0;
    display_document(&g_editor_instance, &g_document);
    editor_cursor_position(0, 0, false);
}

void editor_resize_signal(int sig)
{
    editor_top();
    fflush(stdout);
}

void editor_word_move(int inc)
{
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;
    int new_ms_x = find_next_word(&g_document, ms_x + inc, ms_y + g_editor_instance.term_scroll_offset, inc);
    editor_cursor_position(new_ms_x, ms_y, true);
}

void editor_page_move(int inc)
{
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;

    if (g_editor_instance.term_scroll_offset + ms_y + inc <= 0) {
        editor_top();
    } else if (g_editor_instance.term_scroll_offset + ms_y + inc > g_document.line_count) {
        g_editor_instance.term_scroll_offset = 0;
        editor_cursor_position(ms_x, g_document.line_count - 1, true);
    } else  {
        editor_cursor_position(ms_x, ms_y + inc, true); 
    }

    if (g_document.line_count < g_editor_instance.term_height - 2)
        inc = -inc;

    editor_cursor_position(
        g_editor_instance.mouse_position_x,
        g_editor_instance.mouse_position_y -
        inc / 2, false
    );
}

void editor_mode(uint8_t mode)
{
    g_editor_instance.mode = mode;
    if (mode == EDITOR_MODE_MOVE) {
        cursor_type(CURSTYPE_SOLID_BLOCK);
        g_editor_instance.completion_selected = -1;
        g_editor_instance.completion = -1;
        g_editor_instance.compile_errors = -1;
        g_editor_instance.buffer_checksum = document_checksum(&g_document);
    }
    else if (mode == EDITOR_MODE_EDIT) {
        g_editor_instance.compile_errors = -1;
        cursor_type(CURSTYPE_STEADY_BAR);
    }
    else if (mode == EDITOR_MODE_SLICE) {
        g_editor_instance.select_position_x = g_editor_instance.mouse_position_x;
        g_editor_instance.select_position_y = g_editor_instance.mouse_position_y + g_editor_instance.term_scroll_offset;
        cursor_type(CURSTYPE_STEADY_BAR);
    }

    display_document(&g_editor_instance, &g_document);
    display_info_line(&g_editor_instance, &g_document);
}

void editor_compile()
{
    error_message_t err[25];

    int size = 0;
    if (g_document.type == DOCUMENT_CPP)
        size = compile_gcc(&g_editor_instance, err, 25, g_document.file_name);
    g_editor_instance.compile_errors = size;

    for (int i = 0; i < size; i++) {
        int y = err[i].line - g_editor_instance.term_scroll_offset;
        if (y < 1 || y > g_editor_instance.term_height - 1)
            continue;

        move_cursor(g_document.lines[err[i].line - 1].size + 10, y);
        color(255, 64, 64);
        printf("× ");
        color(100, 100, 100);
        printf("%s", err[i].error);
    }

    display_info_line(&g_editor_instance, &g_document);
}

int editor_completion(int y, int selected)
{
    char word[80];
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;
    int so = g_editor_instance.term_scroll_offset;
    int i = find_next_word(&g_document, ms_x - 1, y, -1);

    if (ms_x - i >= sizeof(word) || ms_y + 1 >= g_editor_instance.term_height)
        return 0;

    int s = 0;
    for (int a = 0; a < ms_x - i + 1; a++) {
        char c = g_document.lines[y].buffer[a + i].c;
        if (c == ' ')
            continue;
        if (!isalpha(c) && c != '_' && !isdigit(c))
            return 0;
        word[s] = c;
        s++;
    }
    word[s] = 0;
    g_editor_instance.completion_word_size = s;

    color(220, 220, 220);
    completion_reset_match();

    int z = 0;
    int match_index = completion_find_match(&g_completer, word);
    int max = clamp(g_editor_instance.term_height - ms_y - 3, 0, 10);

    while (match_index != -1 && z < max) {
        if (z == selected) {
            g_editor_instance.completion_selected = match_index;
            color_background(0, 153, 76);
        } else {
            color_background(30, 30, 30);
        }

        move_cursor(g_editor_instance.mouse_position_x + 6 - s, y + z + 2 - so);
        print_spaces(80);
        move_cursor(g_editor_instance.mouse_position_x + 6 - s, y + z + 2 - so);
        printf(" %s ", g_completer.words[match_index].value);
        match_index = completion_find_match(&g_completer, word);
        z++;
    }

    if (g_editor_instance.completion == -1)
        g_editor_instance.completion = 0;
    if (g_editor_instance.completion >= z - 1)
        g_editor_instance.completion = -1;
    if (z == 1)
        g_editor_instance.completion = 0;
    color_background_revert();
    return z - 1;
}

void editor_goto_line(int line)
{
    if (!line || g_document.line_count < line)
        return;

    line = line - 1;
    int offset = g_editor_instance.term_height / 2;
    int y = line - g_editor_instance.term_scroll_offset;

    if (g_editor_instance.mouse_position_y + g_editor_instance.term_scroll_offset > line) {
        if (line - offset <= 0)
            editor_top();
        else
            editor_cursor_position(g_document.lines[line].size, y - offset, true);
    } else {
        editor_cursor_position(g_document.lines[line].size, y + offset, true);
    }

    y = line - g_editor_instance.term_scroll_offset;
    editor_cursor_position(g_document.lines[line].size, y, true);
}

int editor_tab_pressed(int* new_ms_x, int* new_ms_y, int ms_x, int ms_y)
{
    if (g_editor_instance.completion == -1) {
        insert_tab(&g_document, new_ms_x, new_ms_y, ms_x, ms_y, 1);
        return 0;
    }

    g_editor_instance.mouse_position_x--;
    if (editor_completion(ms_y, g_editor_instance.completion))
        g_editor_instance.completion++;
    g_editor_instance.mouse_position_x++;
    editor_cursor_position(*new_ms_x, *new_ms_y, true);
    return 1;
}

void editor_replace_completion(int* new_ms_x, int* new_ms_y, int ms_x, int ms_y)
{
    if (g_editor_instance.completion_selected != -1) {
        for (int i = 0; i < g_editor_instance.completion_word_size; i++)
            delete_char(&g_document, new_ms_x, new_ms_y, ms_x - i, ms_y, 1);
        editor_cursor_position(*new_ms_x, *new_ms_y, false);

        char* auto_complete = g_completer.words[g_editor_instance.completion_selected].value;
        int size = strlen(auto_complete);
        for (int i = 0; i < size; i++)
            insert_char(&g_document, new_ms_x, new_ms_y, *new_ms_x, *new_ms_y + g_editor_instance.term_scroll_offset, auto_complete[i], 1);
    }
    g_editor_instance.completion_selected = -1;
    g_editor_instance.completion = -1;
}

void editor_compute_syntax_block(int y, int size)
{
    /* TODO: Don't assume the block comment state. */
    int block_comment_open = 0;
    int start_y = g_editor_instance.term_scroll_offset + y - size;
    start_y = clamp(start_y, 0, start_y);
    int end_y = clamp(g_editor_instance.term_scroll_offset + y + size, 0, g_document.line_count);

    for (; start_y < end_y; start_y++)
        if (g_document.type == DOCUMENT_CPP)
            compute_syntax_line(&g_document.lines[start_y], 0, &block_comment_open);
}

void editor_undo(int cluster)
{
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;
    int old_ms_x = ms_x;
    int old_ms_y = ms_y;

    if (!cluster)
        apply_last_undo_action(&g_document, &ms_x, &ms_y);
    else
        apply_last_undo_cluster(&g_document, &ms_x, &ms_y);

    editor_cursor_position(ms_x, ms_y, true);
    editor_compute_syntax_block(ms_y, abs(old_ms_y - ms_y));
    display_document(&g_editor_instance, &g_document);
    g_editor_instance.buffer_checksum = document_checksum(&g_document);
}

int editor_input_edit(int ch)
{
    int so = g_editor_instance.term_scroll_offset;
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;
    int new_ms_x = ms_x;
    int new_ms_y = ms_y;
    uint8_t is_insert = 0;

    switch (ch) {
    case 195 : break;
    case 182 : editor_mode(EDITOR_MODE_MOVE); break;
    case 27 : editor_mode(EDITOR_MODE_MOVE); break;
    case 10 : insert_line(&g_document, &new_ms_x, &new_ms_y, ms_x, ms_y + so, 1); break;
    case 127 : delete_char(&g_document, &new_ms_x, &new_ms_y, ms_x, ms_y + so, 1); break;
    case 9 : 
        if (editor_tab_pressed(&new_ms_x, &new_ms_y, ms_x, ms_y + so))
            return 1;
        break;

    default :
        if (g_editor_instance.completion != -1 && (!isalpha(ch) && !isdigit(ch) && ch != '_')) {
            editor_replace_completion(&new_ms_x, &new_ms_y, ms_x, ms_y + so);
            editor_cursor_position(new_ms_x, new_ms_y, false);
            ms_x = new_ms_x;
        }
        insert_char(&g_document, &new_ms_x, &new_ms_y, ms_x, ms_y + so, ch, 1);
        is_insert = 1;
        break;
    }

    editor_compute_syntax_block(new_ms_y, 10);
    display_document(&g_editor_instance, &g_document);

    if (is_insert) {
        editor_completion(ms_y + g_editor_instance.term_scroll_offset, -1);
    } else {
        g_editor_instance.completion = -1;
        g_editor_instance.completion_selected = -1;
    }

    editor_cursor_position(new_ms_x, new_ms_y, true);
    return 1;
}

void editor_delete()
{
    int so = g_editor_instance.term_scroll_offset;
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;
    int sx = g_editor_instance.select_position_x;
    int sy = g_editor_instance.select_position_y;

    if (g_editor_instance.mode == EDITOR_MODE_MOVE) {
        delete_char(&g_document, &ms_x, &ms_y, ms_x + 1, ms_y + so, 1);
        display_document(&g_editor_instance, &g_document);
        return;
    }

    new_cluster(&g_document.undo_tree);
    delete_selection(&g_document, sx, sy, ms_x, ms_y, &ms_x, &ms_y, so);
    editor_mode(EDITOR_MODE_MOVE);
    editor_cursor_position(ms_x, ms_y, true);
    new_cluster(&g_document.undo_tree);
    display_document(&g_editor_instance, &g_document);
}

static uint32_t input_number;
int editor_input_move(int ch)
{
    int so = g_editor_instance.term_scroll_offset;
    int ms_x = g_editor_instance.mouse_position_x;
    int ms_y = g_editor_instance.mouse_position_y;

    if (isdigit(ch)) {
        input_number = input_number * 10 + (ch - 48);
        return 2;
    }

    switch (ch) {
    case 'U' : editor_undo(1); return 3;
    case 'u' : editor_undo(0); return 3;
    case 'w' : editor_word_move(1); break;
    case 'q' : editor_word_move(-1); break;
    case 'v' : editor_mode(EDITOR_MODE_SLICE); break;
    case 182 : editor_mode(EDITOR_MODE_EDIT); break;
    case 'K' : editor_top(); break;
    case 'J' : editor_cursor_position(ms_x, g_document.line_count - so - 1, true); break;
    case 'k' : editor_cursor_position(ms_x, ms_y - 1, true); break;
    case 'j' : editor_cursor_position(ms_x, ms_y + 1, true); break;
    case 'h' : editor_cursor_position(ms_x - 1, ms_y, true); break;
    case 'l' : editor_cursor_position(ms_x + 1, ms_y, true); break;
    case 10  : editor_page_move(g_editor_instance.term_height - 1); break;
    case 11  : editor_page_move(-(g_editor_instance.term_height - 1)); break;
    case 's' : editor_save_document(); break;
    case 'W' : editor_cursor_position(g_document.lines[ms_y + so].size, ms_y, false); break;
    case 'Q' : editor_cursor_position(0, ms_y, false); break;
    case 'g' : editor_goto_line(input_number); return 3;
    case 'd' : editor_delete(); break;

    case 27 :  if (g_editor_instance.mode == EDITOR_MODE_SLICE) {
                   editor_mode(EDITOR_MODE_MOVE);
                   return 1;
                }
               return 0;

    case 'V' : editor_mode(EDITOR_MODE_SLICE);
               g_editor_instance.select_position_x = 0;
               editor_cursor_position(g_document.lines[ms_y + so].size, ms_y, false);
               display_document(&g_editor_instance, &g_document);
               break;

    case 'c' : editor_save_document();
               editor_compile();
               break;

    case 'o' : editor_cursor_position(ms_x, ms_y + 1, true);
               insert_line(&g_document, &ms_x, &ms_y, 0, ms_y + 1, 1);
               editor_mode(EDITOR_MODE_EDIT);
               editor_cursor_position(0, ms_y, true);
               display_document(&g_editor_instance, &g_document);
               break;

    case 'O' : insert_line(&g_document, &ms_x, &ms_y, 0, ms_y, 1);
               editor_mode(EDITOR_MODE_EDIT);
               editor_cursor_position(0, ms_y - 1, true);
               display_document(&g_editor_instance, &g_document);
               break;
    }

    return 1;
}

uint8_t editor_input()
{
    int ch = getchar();
    int res = 1;

    if (g_editor_instance.mode == EDITOR_MODE_EDIT) {
        res = editor_input_edit(ch);
    }
    else {
        res = editor_input_move(ch);

        if (res == 1) {
            while (input_number > 1) {
                editor_input_move(ch);
                input_number--;
            }
        }

        if (res == 3 || res == 1)
            input_number = 0;

        if (g_editor_instance.mode == EDITOR_MODE_SLICE)
            display_document(&g_editor_instance, &g_document);
        display_info_line(&g_editor_instance, &g_document);
    }

    return res;
}

void editor_init(const char* config_search_file)
{
    init_syntax_engine(&g_completer);
    signal(SIGWINCH, editor_resize_signal);
    g_editor_instance.mode = EDITOR_MODE_MOVE;
    g_editor_instance.term_scroll_offset = 0;
    g_editor_instance.file_checksum = 0;
    g_editor_instance.buffer_checksum = 0;
    g_editor_instance.completion = -1;
    g_editor_instance.completion_selected = -1;
    input_number = 0;

    terminal_size(&g_editor_instance.term_height, &g_editor_instance.term_width);
    cursor_type(CURSTYPE_SOLID_BLOCK);
    canonical_mode_on();
    clear();

    if (!strlen(config_search_file))
        return;

    FILE* config_file = file_find_walk(config_search_file, ".ea", g_editor_instance.compile_path, 1024);
    strcpy(g_editor_instance.compile_command, "g++ %s -fsyntax-only -Werror 2>&1");
    if (config_file) {
        editor_load_config(config_file);
        fclose(config_file);
    }

    getcwd(g_editor_instance.runtime_path, sizeof(g_editor_instance.runtime_path));
    file_to_path(g_editor_instance.compile_path);
}

void editor_uninit()
{
    canonical_mode_off();
    reset_all();
    clear();
}

int editor_edit_file(const char* name)
{
    file_t file;
    if (file_read(name, &file) != 0)
        return 1;

    editor_init(name);
    document_from_file(name, &file, &g_document);
    g_editor_instance.file_checksum = document_checksum(&g_document);
    g_editor_instance.buffer_checksum = g_editor_instance.file_checksum;
    g_editor_instance.compile_errors = -1;
    file_delete_buffer(&file);

    if (g_document.type == DOCUMENT_CPP)
        compute_syntax(&g_document, &g_completer);

    display_document(&g_editor_instance, &g_document);
    editor_cursor_position(0, 0, false);
    move_cursor(6, 1);

    uint8_t is_running = 1;
    while (is_running)
        is_running = editor_input();

    editor_uninit();
    destroy_document(&g_document);
    completion_delete_instance(&g_completer);
    return 0;
}
