#include <editor.h>
#include <stdio.h>

int main(int argc, char** argv)
{
    char* file = argv[1];
    editor_edit_file(file);
}
