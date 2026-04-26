#include <errors.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

int compile_gcc(editor_instance_t* editor, error_message_t* e, int esiz, const char* file)
{
    FILE *fp = 0;
    char buffer[1024];
    uint32_t size = strlen(file);
    uint32_t matches = 0;

    sprintf(buffer, editor->compile_command, file);
    chdir(editor->compile_path);
    fp = popen(buffer, "r");
    chdir(editor->runtime_path);

    if (fp == NULL)
        return -1;

    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        int s = strlen(buffer);
        uint8_t match = 1;
        int line_no = 0;
        int ptr = 0;
        buffer[s - 1] = 0;

        if (s < size || (strncmp(buffer, "g++", 3) == 0))
            continue;

        uint32_t z1 = 0;
        uint32_t z2 = 0;

        while (buffer[z2] != ':')
            z2++;
        z1 = size - 1;
        while (file[z1] != '/' && z1 >= 0) {
            int i = z2 - (size - z1);
            if (i < 0) {
                match = 0;
                break;
            }
            if (file[z1] != buffer[i])
                match = 0;
            z1--;
        }

        if (match && buffer[z2] == ':') {
            char num[100];
            for (ptr = z2 + 1; ptr < z2 + 100 - 1; ptr++) {
                if (buffer[ptr] == ':')
                    break;
                num[ptr - z2 - 1] = buffer[ptr];
                num[ptr - z2] = '\0';
                line_no = atoi(num);
            }
            while (buffer[ptr - 1] != ' ')
                ptr++;
            if (strncmp((char*)buffer + ptr, "fatal error", 11) == 0)
                ptr += 13;
            if (strncmp((char*)buffer + ptr, "error", 5) == 0)
                ptr += 7;
        }

        if (match && line_no) {
            int n = clamp(strlen((char*)buffer + ptr), 0, 100);
            memset(e[matches].error, 0, 100);
            strncpy(e[matches].error, (char*)buffer + ptr, n);
            e[matches].line = line_no;

            matches++;
            if (matches == esiz)
                return matches;
        }
    }

    pclose(fp);
    return matches;
}
