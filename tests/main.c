#include <stdio.h>
#include <unistd.h>

/*
this is a 
comment
*/

int main(int argc, char** argv)
{
    printf("%s\n", file);
    printf("%d\n", argc);
}

void abc()
{
    int i = 1337;
    return -1; // this line contains an error
}

extern void welc();

static int function()
{
    welc();
    int z = 0xffa;
    return 1;
}