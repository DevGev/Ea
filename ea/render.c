#include <render.h>
#include <selection.h>
#include <syntax.h>
#include <string.h>

/* TODO: Reduce calls to printf(...); when rendering document buffer. */

void display_line_number(editor_instance_t* editor, uint32_t l)
{
    int num = l + editor->term_scroll_offset;
    int8_t places = clamp(count_places(num), 0, 8);
    int8_t indent = 5 - places;

    move_cursor(indent, l);
    color(92, 92, 92);
    printf("%d ", num);
}

void display_document(editor_instance_t* editor, document_t* doc)
{
    terminal_size(&editor->term_height, &editor->term_width);
    int so = editor->term_scroll_offset;
    int line_count = clamp(doc->line_count, 0, editor->term_height - 1);
    int r, g, b;

    for (int y = 0; y < line_count; y++) {
        move_cursor(0, y + 1);
        clear_current_line(CLEAR_LINE_ALL);
        display_line_number(editor, y + 1);

        move_cursor(6, y + 1);
        if (y + so >= doc->line_count)
            break;

        for (int c = 0; c < doc->lines[y + so].size; c++) {
            if (editor->mode == EDITOR_MODE_SLICE && is_selected(c, y + so, editor->select_position_x, 
                    editor->select_position_y, editor->mouse_position_x, editor->mouse_position_y + so))
                color_background(30, 30, 30);

            color_group_to_rgb(&r, &g, &b, doc->lines[y + so].buffer[c].color_group);
            color(r, g, b);
            printf("%c", doc->lines[y + so].buffer[c].c);

            if (editor->mode == EDITOR_MODE_SLICE)
                color_background_revert();
        }
    }

    color(80, 80, 80);
    int h = editor->term_height - 1;
    int z = h - ((editor->term_scroll_offset + h) - doc->line_count);

    for (int y = z; y < h; y++) {
        move_cursor(0, y + 1);
        clear_current_line(CLEAR_LINE_ALL);
        printf("~\n");
    }

    display_info_line(editor, doc);
}

void display_info_line_mode(editor_instance_t* editor)
{
    move_cursor(0, editor->term_height);
    toggle_bold(1);
    color(8, 8, 8);

    if (editor->mode == EDITOR_MODE_EDIT) {
        color_background(240, 138, 255);
        printf("  EDIT  ");
    }

    if (editor->mode == EDITOR_MODE_MOVE) {
        color_background(141, 180, 255);
        printf("  MOVE  ");
    }

    if (editor->mode == EDITOR_MODE_SLICE) {
        color_background(101, 220, 120);
        printf("  SLICE  ");
    }

    toggle_bold(0);
}

void display_info_line_buffer_name(editor_instance_t* editor, const char* name)
{
    color_background(26, 26, 26);
    color(174, 174, 174);
    printf(" %s", name);

    if (editor->buffer_checksum != editor->file_checksum)
        printf(" [+]");
    
    printf(" ");
    if (editor->compile_errors > 0) {
        color(255, 64, 64);

        (editor->compile_errors > 1) ?
            printf(" × failed %d errors", editor->compile_errors) :
            printf(" × failed %d error", editor->compile_errors);
    }
    else if (editor->compile_errors == 0) {
        color(64, 200, 64);
        printf(" ✓ passed");
    }
}

void display_info_line_stats(editor_instance_t* editor, document_t* doc)
{
    char buffer[1024];
    int y = editor->term_scroll_offset + editor->mouse_position_y + 1;
    sprintf(buffer, " [%d/%d] ", y, doc->line_count);
    move_cursor(editor->term_width - strlen(buffer) + 1, editor->term_width);
    toggle_bold(1);
    color_background(141, 180, 255);
    color(45, 45, 45);
    printf("%s", buffer);
    color_background(26, 26, 26);
    color(174, 174, 174);
    toggle_bold(0);

    if (doc->type == DOCUMENT_CPP) {
        move_cursor(editor->term_width - strlen(buffer) - 6, editor->term_width);
        printf("C/C++");
    }

    if (doc->type == DOCUMENT_PLAIN) {
        move_cursor(editor->term_width - strlen(buffer) - 6, editor->term_width);
        printf("plain");
    }
}

void display_info_line(editor_instance_t* editor, document_t* doc)
{
    int mx = editor->mouse_position_x;
    int my = editor->mouse_position_y;

    move_cursor(0, editor->term_height);
    clear_current_line(CLEAR_LINE_ALL);

    color_background(26, 26, 26);
    for (uint32_t i = 0; i < editor->term_width; i++)
        printf(" ");

    display_info_line_mode(editor);
    display_info_line_buffer_name(editor, doc->file_name);
    display_info_line_stats(editor, doc);

    color_background_revert();
    move_cursor(mx + 6, my + 1);
    toggle_bold(0);
}
