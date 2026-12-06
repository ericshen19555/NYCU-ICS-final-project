#pragma once

enum LoopAction {
    LOOP_OK, LOOP_FUCK, LOOP_QUIT
};

enum LoopAction command_loop(void);
