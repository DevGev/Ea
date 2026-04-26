#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <util/util.h>
#include <util/file.h>
#include <undo.h>
#include <stdint.h>

#define DOCUMENT_PLAIN 1
#define DOCUMENT_CPP 2

uint64_t document_checksum(document_t* doc);
uint8_t document_from_file(const char* name, file_t* file, document_t* doc);
uint8_t document_to_file(const char* name, document_t* doc);
void destroy_document(document_t* doc);
uint32_t find_next_word(document_t* doc, int offset, int l, int inc);
void document_raw_mode(uint8_t toggle);

/* actions which modify the document and have to be described in undo.c */
void delete_line(document_t* doc, int* rx, int* ry, int l, uint8_t undo);
void insert_line(document_t* doc, int* rx, int* ry, int i, int l, uint8_t u);
void delete_char(document_t* doc, int* rx, int* ry, int i, int l, uint8_t u);
void insert_char(document_t* doc, int* rx, int* ry, int i, int l, char c, uint8_t u);
void insert_tab(document_t* doc, int* rx, int* ry, int i, int l, uint8_t u);

#endif
