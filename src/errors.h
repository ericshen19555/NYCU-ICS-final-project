#pragma once
#define FUCK_PREFIX          "[FUCKED UP] "
#define FUCK_READING_LINE    "fucked when reading a line.\n"
#define FUCK_INPUTED_LINE    "the inputed line was fucked.\n"
#define FUCK_COMMAND         "the inputed command was fucked.\n"
#define FUCK_ARGUMENT        "the inputed argument was fucked.\n"
#define FUCK_FILE            "fucked when fucking a file.\n"

#define FUCKING(msg) \
    fprintf(stderr, FUCK_PREFIX "%s (at %s:%d)\n", msg, __FILE_NAME__, __LINE__)
