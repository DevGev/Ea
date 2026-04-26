#ifndef FILE_H
#define FILE_H

#include <stdint.h>
#include <stdio.h>

typedef struct file {
    char* buffer;
    uint32_t size;
} file_t;

uint8_t file_write(const char* name, file_t* file);
uint8_t file_read(const char* name, file_t* file);
uint8_t file_delete_buffer(file_t* file);
FILE* file_find_walk(const char* search_path, const char* file_name, char* buff, uint32_t s);
void file_extension(const char* file_name, char* ext, int n);
void file_to_path(char* file_path);

#endif
