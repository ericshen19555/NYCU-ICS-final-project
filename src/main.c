#include "common.h"
#include "command.h"

int main(void) {
    enum Result res;
    while (true) {
        res = commands_handler();
        if (res == FUCK || res == QUIT) break;
    }
    return (res == QUIT) ? 0 : 1;
}
