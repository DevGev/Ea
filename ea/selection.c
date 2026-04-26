#include <selection.h>

uint8_t is_reverse_selection(int sy, int my)
{
    return !(sy <= my);
}

uint8_t is_selected(int x, int y, int sx, int sy, int mx, int my)
{
    int sy_min = (sy <= my) ? sy : my;
    int sy_max = (sy_min == sy) ?  my : sy;
    int sx_min = (sx <= mx) ? sx : mx;
    int sx_max = (sx_min == sx) ? mx : sx;
    int reverse_selection = (sy_min != sy);

    if (y < sy_min || y > sy_max)
        return 0;

    if (y != sy_min && y != sy_max)
        return 1;

    if (sy_min == sy_max && x >= sx_min && x < sx_max)
        return 1;

    if (reverse_selection && sy_min != sy_max) {
        if (y == sy_max)
            if (x < sx)
                return 1;
        if (y == sy_min)
            if (x >= mx)
                return 1;
    }

    if (!reverse_selection && sy_min != sy_max) {
        if (y == sy_min)
            if (x >= sx)
                return 1;
        if (y == sy_max)
            if (x < mx)
                return 1;
    }

    return 0;
}

void delete_selection(document_t* doc, int sx, int sy, int mx, int my, int* rx, int* ry, int so)
{
    my += so;
    int sy_min = (sy <= my) ? sy : my;
    int sy_max = (sy_min == sy) ?  my : sy;
    int sx_min = (sx <= mx) ? sx : mx;
    int sx_max = (sx_min == sx) ? mx : sx;
    int reverse_selection = (sy_min != sy);
    document_raw_mode(1);

    if (sy_min == sy_max) {
        for (int i = sx_min; i < sx_max; i++)
            delete_char(doc, rx, ry, sx_min + 1, sy_min, 1);
        if (doc->lines[sy_min].size == 0) {
            delete_line(doc, rx, ry, sy_min + 1, 1);
            *ry = *ry + 1;
            *rx = 0;
        }
        document_raw_mode(0);
        return;
    }

    int line = sy_min + 1;
    while (line != sy_max) {
        while (doc->lines[sy_min + 1].size != 0)
            delete_char(doc, rx, ry, 1, sy_min + 1, 1);
        delete_char(doc, rx, ry, 0, sy_min + 1, 1);
        line++;
    }

    if (reverse_selection) {
        for (int i = 0; i < sx; i++)
            delete_char(doc, rx, ry, 1, sy_min + 1, 1);
        int size = doc->lines[sy_min ].size;
        for (int i = mx; i < size; i++)
            delete_char(doc, rx, ry, mx + 1, sy_min, 1);
        delete_char(doc, rx, ry, 0, sy_min + 1, 1);
        *rx = mx;
        *ry = my;
    }

    if (!reverse_selection) {
        for (int i = 0; i < mx; i++)
            delete_char(doc, rx, ry, 1, sy_min + 1, 1);
        int size = doc->lines[sy_min].size;
        for (int i = sx; i < size; i++)
            delete_char(doc, rx, ry, sx + 1, sy_min, 1);
        delete_char(doc, rx, ry, 0, sy_min + 1, 1);
    }

    document_raw_mode(0);
}
