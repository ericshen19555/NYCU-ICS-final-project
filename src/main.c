#include "common.h"
#include "command.h"

int main(void) {
    enum Result res = command_loop();
    return (res == QUIT) ? 0 : 1;
}
