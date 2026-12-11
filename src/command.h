#pragma once
#include <stdio.h>

enum LoopAction {
    LOOP_OK, LOOP_FUCK, LOOP_QUIT
};

enum LoopAction command_loop(void);
enum LoopAction command_loop_stream(FILE *input);
