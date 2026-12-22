#include <stdlib.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc < 2)
        return 1;

    setenv("LD_PRELOAD", "/system/lib64/libshiba_apilevel.so", 1);
    execv(argv[1], argv + 1);

    return 1;
}
