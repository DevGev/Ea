#include <util/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>

uint8_t file_write(const char* name, file_t* file)
{
    int fd = open(name, O_RDWR);
    if (fd < 0) {
        close(fd);
        return -fd;
    }

    write(fd, file->buffer, file->size);
    close(fd);
    return 0;
}

uint8_t file_read(const char* name, file_t* file)
{
    file->size = 0;
    file->buffer = 0;

    int fd = open(name, O_RDONLY);
    if (fd < 0) {
        close(fd);
        return -fd;
    }

    struct stat stat;
    fstat(fd, &stat);

    file->size = stat.st_size;
    file->buffer = (char*)malloc(file->size);
    read(fd, file->buffer, file->size);

    if (file->size == 0 || file->buffer[file->size - 1] != '\n') {
        file->buffer = (char*)realloc(file->buffer, file->size + 1);
        file->buffer[file->size] = '\n';
        file->size += 1;
    }

    close(fd);
    return 0;
}

uint8_t file_delete_buffer(file_t* file)
{
    if (file->size == 0)
        return 1;

    free(file->buffer);
    file->size = 0;
    file->buffer = 0;
    return 0;
}

FILE* file_find_walk(const char* search_path, const char* file_name, char* buff, uint32_t s)
{
    int s1 = strlen(search_path);
    int s2 = strlen(file_name);
    int ptr = s1 - 1;
    if (s1 + s2 > s)
        return 0;

    strncpy(buff, search_path, s1);
    while (ptr > 0) {
        while (search_path[ptr] != '/' && ptr)
            ptr--;
        strncpy(buff + ptr + 1, file_name, s2);
        buff[ptr + 1 + s2] = '\0';
        if (access(buff, F_OK) == 0)
            return fopen(buff, "r");
        ptr--;
    }

    if (s1 > s2 + 2) {
        buff[0] = '.';
        buff[1] = '/';
        strncpy(buff + 2, file_name, s2);
        buff[2 + s2] = '\0';
        if (access(buff, F_OK) == 0)
            return fopen(search_path, "r");
    }

    return 0;
}

void file_extension(const char* file_name, char* ext, int n)
{
    int size = strlen(file_name);
    int ptr = size - 1;
    while (file_name[ptr] != '.' && ptr > 0)
        ptr--;

    if (size - ptr - 1 >= n)
        return;

    strncpy(ext, file_name + ptr, size - ptr);
    ext[size - ptr] = '\0';
}

void file_to_path(char* file_path)
{
    int s1 = strlen(file_path);
    int ptr = s1 - 1;
    while (file_path[ptr] != '/' && ptr)
        ptr--;
    file_path[ptr + 1] = 0;
}
