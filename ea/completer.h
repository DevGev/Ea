#ifndef COMPLETER_H
#define COMPLETER_H

#include <util/types.h>

typedef struct completion_word {
    char* value;
    uint32_t value_hash;
} completion_word_t;

typedef struct completion_instance {
    uint32_t word_count;
    completion_word_t* words;
} completion_instance_t;

void completion_add_word(completion_instance_t* comp, const char* word);
void completion_delete_instance(completion_instance_t* comp);
int completion_find_match(completion_instance_t* comp, const char* word);
void completion_reset_match();
int completion_exists(completion_instance_t* comp, const char* word, uint32_t word_hash);

#endif
