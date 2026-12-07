// TODO: 最小化對 data_struct 的依賴，由底層 struct 自行實作接口 type
// TODO: vector, heap for gift
// TODO: Stateful Fuzzing + OOM testing
// TODO: refactor: 減少內部邏輯對自己 public API 的依賴，優先寫成 static function

#include "common.h"
#include "command.h"

int main(void) {
    enum LoopAction res = command_loop();
    return (res == LOOP_QUIT) ? 0 : 1;
}
