#include <completer.h>
#include <util/util.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void completion_delete_instance(completion_instance_t* comp)
{
    for (int i = 0; i < comp->word_count; i++)
        free(comp->words[i].value);
    free(comp->words);
}

void completion_add_word(completion_instance_t* comp, const char* word)
{
    uint32_t word_hash = string_hash(word);
    if (completion_exists(comp, word, word_hash) != -1 || comp->word_count >= 1000)
        return;

    int size = strlen(word);
    comp->word_count += 1;
    comp->words = (completion_word_t*)realloc(comp->words, sizeof(completion_word_t) * comp->word_count);
    comp->words[comp->word_count - 1].value = (char*)malloc(size + 1);
    comp->words[comp->word_count - 1].value_hash = word_hash;
    comp->words[comp->word_count - 1].value[size] = '\0';
    strncpy(comp->words[comp->word_count - 1].value, word, size);
}

int completion_exists(completion_instance_t* comp, const char* word, uint32_t word_hash)
{
    if (!word_hash)
        word_hash = string_hash(word);

    for (int i = 0; i < comp->word_count; i++)
        if (comp->words[i].value_hash == word_hash)
            return i;
    return -1;
}

int g_current_index = 0;
void completion_reset_match()
{
    g_current_index = 0;
}

int completion_find_match(completion_instance_t* comp, const char* word)
{
    int max = strlen(word);
    for (; g_current_index < comp->word_count; g_current_index++) {
        uint8_t is_match = 1;
        int size = strlen(comp->words[g_current_index].value);

        for (int x = 0; x < max; x++) {
            if (size < max || comp->words[g_current_index].value[x] != word[x] || size == max) {
                is_match = 0;
                break;
            }
        }
    
        if (is_match) {
            g_current_index++;
            return g_current_index - 1;
        }
    }

    g_current_index = 0;
    return -1;
}
