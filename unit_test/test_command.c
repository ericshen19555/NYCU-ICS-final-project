#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "command.h"
#include "fail_alloc.h"

static void write_file(const char *path, const char *body) {
    FILE *fp = fopen(path, "w");
    cr_assert_not_null(fp);
    cr_assert_geq(fputs(body, fp), 0);
    cr_assert_eq(fclose(fp), 0);
}

Test(command, full_spec_command_flow_and_file_open_errors) {
    char stock_path[] = "/tmp/inventory-stock-XXXXXX";
    char save_path[] = "/tmp/inventory-save-XXXXXX";
    int stock_fd = mkstemp(stock_path);
    int save_fd = mkstemp(save_path);
    cr_assert_geq(stock_fd, 0);
    cr_assert_geq(save_fd, 0);
    close(stock_fd);
    close(save_fd);
    write_file(stock_path, "A###Alpha@@@3&&&50\nB###Beta@@@2&&&20\n");

    char input_text[2048];
    snprintf(input_text, sizeof(input_text),
        "IMPORT %s\nPRICE A 1000\nPRICE B 300\nPROMO A 1 B 50\n"
        "CART C\nADD C A 1\nADD C B 1\nCHECKOUT C\n"
        "QUERY A\nQUERY missing\nREPORT\nSAVE %s\nLOAD %s\nQUERY B\n"
        "IMPORT /tmp/no-such-inventory-file\nPRICE missing 5\n"
        "LOAD /tmp/no-such-inventory-file\nSAVE /no-such-dir/save\n"
        "CART E\nADD E B 999\nCHECKOUT E\nADD C A 1\nQUIT\n",
        stock_path, save_path, save_path);
    FILE *in = tmpfile();
    FILE *out = tmpfile();
    cr_assert_not_null(in);
    cr_assert_not_null(out);
    cr_assert_eq(fwrite(input_text, 1, strlen(input_text), in), strlen(input_text));
    rewind(in);
    fflush(stdout);
    int old_out = dup(STDOUT_FILENO);
    cr_assert_geq(old_out, 0);
    cr_assert_eq(dup2(fileno(out), STDOUT_FILENO), STDOUT_FILENO);
    enum LoopAction result = command_loop_stream(in);
    fflush(stdout);
    cr_assert_eq(dup2(old_out, STDOUT_FILENO), STDOUT_FILENO);
    close(old_out);
    rewind(out);
    char output[8192];
    size_t n = fread(output, 1, sizeof(output) - 1, out);
    output[n] = '\0';
    cr_assert_eq(result, LOOP_QUIT);
    cr_assert(strstr(output, "OK IMPORT 2\n") != NULL);
    cr_assert(strstr(output, "GIFT ") != NULL);
    cr_assert(strstr(output, "ERR NO_PRODUCT\n") != NULL);
    cr_assert(strstr(output, "ERR FILE_OPEN\n") != NULL);
    cr_assert(strstr(output, "ERR INSUFFICIENT B\n") != NULL);
    cr_assert(strstr(output, "BYE\n") != NULL);
    fclose(in);
    fclose(out);
    unlink(stock_path);
    unlink(save_path);
}

Test(command, rejects_overlong_line_and_eof) {
    FILE *in = tmpfile();
    cr_assert_not_null(in);
    for (int i = 0; i < 150; ++i) fputc(' ', in);
    fputs("\n", in);
    rewind(in);
    cr_assert_eq(command_loop_stream(in), LOOP_FUCK);
    fclose(in);

    in = tmpfile();
    cr_assert_not_null(in);
    cr_assert_eq(command_loop_stream(in), LOOP_FUCK);
    fclose(in);
}

Test(command, rejects_unknown_command) {
    FILE *in = tmpfile();
    cr_assert_not_null(in);
    fputs("NOT_A_COMMAND\n", in);
    rewind(in);
    cr_assert_eq(command_loop_stream(in), LOOP_FUCK);
    fclose(in);
}

Test(command, rejects_zero_quantity_add) {
    FILE *in = tmpfile();
    cr_assert_not_null(in);
    fputs("ADD C P 0\n", in);
    rewind(in);
    int old_in = dup(STDIN_FILENO);
    cr_assert_geq(old_in, 0);
    cr_assert_eq(dup2(fileno(in), STDIN_FILENO), STDIN_FILENO);
    clearerr(stdin);
    cr_assert_eq(fseek(stdin, 0, SEEK_SET), 0);
    cr_assert_eq(command_loop(), LOOP_FUCK);
    cr_assert_eq(dup2(old_in, STDIN_FILENO), STDIN_FILENO);
    close(old_in);
    clearerr(stdin);
    fclose(in);
}

Test(command, handles_read_error_and_store_allocation_failure) {
    int fds[2];
    cr_assert_eq(pipe(fds), 0);
    close(fds[1]);
    FILE *pipe_input = fdopen(fds[0], "r");
    cr_assert_not_null(pipe_input);
    cr_assert_eq(command_loop_stream(pipe_input), LOOP_FUCK);
    fclose(pipe_input);

    FILE *in = tmpfile();
    cr_assert_not_null(in);
    fputs("QUIT\n", in);
    rewind(in);
    fail_alloc_after(1);
    cr_assert_eq(command_loop_stream(in), LOOP_FUCK);
    fail_alloc_disable();
    fclose(in);
}

static enum LoopAction run_command_text(const char *text) {
    FILE *in = tmpfile();
    cr_assert_not_null(in);
    cr_assert_eq(fwrite(text, 1, strlen(text), in), strlen(text));
    rewind(in);
    enum LoopAction result = command_loop_stream(in);
    fclose(in);
    return result;
}

Test(command, missing_arguments_and_trailing_arguments) {
    const char *invalid[] = {
        "IMPORT\n", "PRICE\n", "PRICE P\n", "PROMO\n", "PROMO A\n",
        "PROMO A 1\n", "PROMO A 1 B\n", "CART\n", "ADD\n", "ADD C\n",
        "ADD C P\n", "CHECKOUT\n", "QUERY\n", "SAVE\n", "LOAD\n",
        "QUIT extra\n", "REPORT extra\n"
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        cr_assert_eq(run_command_text(invalid[i]), LOOP_FUCK, "input %zu", i);
    }
}
