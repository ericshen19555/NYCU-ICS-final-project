#include "common.h"
#include "command.h"

int main(void) {
    enum LoopAction res = command_loop();
    return (res == LOOP_QUIT) ? 0 : 1;
}
