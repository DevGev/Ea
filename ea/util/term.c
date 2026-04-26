#include <util/term.h>
#include <util/util.h>
#include <unistd.h>
#include <termio.h>

void toggle_bold(uint8_t toggle)
{
    if (toggle)
        printf("\033[1m");
    else
        printf("\033[22m");
}

void move_cursor(uint32_t x, uint32_t y)
{
    printf("\033[%d;%dH", y, x);
}

void cursor_type(uint8_t type)
{
    printf("\033[%d q", type);
}

void default_color_foreground(const char* hexc)
{
    printf("\033]10;%s\007", hexc);
}

void default_color_background(const char* hexc)
{
    printf("\033]11;%s\007", hexc);
}

void canonical_mode_on()
{
    struct termios info;
    tcgetattr(0, &info);
    info.c_lflag &= ~ECHO;
    info.c_lflag &= ~ICANON;
    info.c_cc[VMIN] = 1;
    info.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &info);
}

void canonical_mode_off()
{
    struct termios info;
    tcgetattr(0, &info);
    info.c_lflag |= ICANON;
    tcsetattr(0, TCSANOW, &info);
}

void clear()
{
    printf("\033[2J\033[1;1H");
}

void clear_current_line(int mode)
{
    printf("\033[%dK", mode);
}

void terminal_size(int* rows, int* cols)
{
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    *rows = w.ws_row;
    *cols = w.ws_col;
}


/* store last color */
int last_fr = -1;
int last_fg = -1;
int last_fb = -1;

void color(uint16_t r, uint16_t g, uint16_t b)
{
    if (r == last_fr && g == last_fg && b == last_fb)
        return;

    last_fr = r;
    last_fg = g;
    last_fb = b;
    printf("\033[38;2;%d;%d;%dm", r, g, b);
}

void color_background_revert()
{
    printf("\033[49m");
}

void color_background(uint16_t r, uint16_t g, uint16_t b)
{
    printf("\033[48;2;%d;%d;%dm", r, g, b);
}

void print_spaces(uint32_t count)
{
    for (int i = 0; i < count; i++)
        printf(" ");
}

void reset_all()
{
    printf("\033[0m");
}
