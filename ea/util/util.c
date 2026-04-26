#include <util/util.h>
#include <string.h>

uint8_t count_places(int n)
{
    if (n < 10) return 1;
    if (n < 100) return 2;
    if (n < 1000) return 3;
    if (n < 10000) return 4;
    if (n < 100000) return 5;
    if (n < 1000000) return 6;
    if (n < 10000000) return 7;
    if (n < 100000000) return 8;
    if (n < 1000000000) return 9;
    return 10;
}

int clamp(int x, int min, int max)
{
    if (x < min)
        return min;
    if (x > max)
        return max;
    return x;
}

int count_lines(const char* str, int max)
{
    int total_line = 0;
    for (int i = 0; i < max; i++)
        if (str[i] == '\n')
            total_line++;
    return total_line;
}

int find_line(const char* str, int line, int max)
{
    int i = 0;
    int l = 0;

    while (l != line && i < max) {
        if (str[i] == '\n')
            ++l;
        ++i;
    }

    return i;
}

uint32_t string_hash(const char* str)
{
    uint32_t result = 5381;
    const char* p = str;
    while (*p != '\0') {
        result = (result << 5) + result + *p;
        ++p;
    }
    return result;
}

uint32_t characters_hash(character_t* str, uint32_t size)
{
    uint32_t result = 5381;
    uint32_t i = 0;
    while (i < size) {
        result = (result << 5) + result + str[i].c;
        ++i;
    }
    return result;
}
