#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "error.h"

Test(error_macro, null_message_suppresses_diagnostic) {
    fflush(stderr);
    int old_stderr = dup(STDERR_FILENO);
    cr_assert_geq(old_stderr, 0);
    FILE *capture = tmpfile();
    cr_assert_not_null(capture);
    cr_assert_eq(dup2(fileno(capture), STDERR_FILENO), STDERR_FILENO);

    cr_assert(NULL_then_fuck(NULL, NULL));

    fflush(stderr);
    cr_assert_eq(dup2(old_stderr, STDERR_FILENO), STDERR_FILENO);
    close(old_stderr);
    rewind(capture);
    cr_assert_eq(fgetc(capture), EOF);
    fclose(capture);
}
