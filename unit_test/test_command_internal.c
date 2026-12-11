#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "fail_alloc.h"
#include "store.h"
#include "../src/command.c"

static enum LoopAction handle_text_with_failure(struct Store *store, const char *text, size_t fail_at) {
    FILE *in = tmpfile();
    cr_assert_not_null(in);
    cr_assert_eq(fwrite(text, 1, strlen(text), in), strlen(text));
    rewind(in);
    if (fail_at != 0) fail_alloc_after(fail_at);
    enum LoopAction result = commands_handler(store, in);
    fail_alloc_disable();
    fclose(in);
    return result;
}

static enum LoopAction handle_text(struct Store *store, const char *text) {
    return handle_text_with_failure(store, text, 0);
}

static char *make_file(const char *body) {
    char *path = malloc(sizeof("/tmp/inventory-command-XXXXXX"));
    cr_assert_not_null(path);
    strcpy(path, "/tmp/inventory-command-XXXXXX");
    int fd = mkstemp(path);
    cr_assert_geq(fd, 0);
    cr_assert_eq(write(fd, body, strlen(body)), (ssize_t)strlen(body));
    close(fd);
    return path;
}

static struct Store *store_with_stock(const char *body) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *fp = tmpfile();
    cr_assert_not_null(fp);
    cr_assert_eq(fwrite(body, 1, strlen(body), fp), strlen(body));
    rewind(fp);
    cr_assert_eq(store_import(s, fp, NULL), RES_OK);
    fclose(fp);
    return s;
}

Test(command_internal, unreachable_defensive_dispatch_paths) {
    FILE *fp = NULL;
    cr_assert_eq(file_open(NULL, "r", &fp), RES_FUCK);
    struct Store *s = new_store();
    cr_assert_not_null(s);
    struct Command *quit = lookup_command("QUIT", 4);
    enum CommandId saved_id = quit->id;
    quit->id = (enum CommandId)99;
    cr_assert_eq(handle_text(s, "QUIT\n"), LOOP_FUCK);
    quit->id = saved_id;
    free_store(s);
}

Test(command_internal, store_failures_propagate_through_dispatch) {
    char *stock_path = make_file("A###A@@@2&&&1\nB###B@@@2&&&1\nC###C@@@2&&&1\nD###D@@@2&&&1\nE###E@@@2&&&1\n");
    char command[512];

    struct Store *s = new_store();
    cr_assert_not_null(s);
    snprintf(command, sizeof(command), "IMPORT %s\n", stock_path);
    cr_assert_eq(handle_text_with_failure(s, command, 1), LOOP_FUCK);
    free_store(s);

    s = store_with_stock("A###A@@@2&&&1\nB###B@@@2&&&1\nC###C@@@2&&&1\nD###D@@@2&&&1\nE###E@@@2&&&1\n");
    for (const char *pid = "ABCD"; *pid; ++pid) {
        char id[2] = {*pid, '\0'};
        cr_assert_eq(store_prod_price(s, id, 10), RES_OK);
    }
    cr_assert_eq(store_new_cart(s, "CART"), RES_OK);
    cr_assert_eq(handle_text_with_failure(s, "PRICE E 10\n", 1), LOOP_FUCK);
    free_store(s);

    s = store_with_stock("A###A@@@2&&&1\n");
    cr_assert_eq(handle_text_with_failure(s, "CART C\n", 1), LOOP_FUCK);
    free_store(s);

    s = store_with_stock("A###A@@@2&&&1\n");
    cr_assert_eq(store_new_cart(s, "C"), RES_OK);
    cr_assert_eq(handle_text_with_failure(s, "ADD C A 1\n", 1), LOOP_FUCK);
    free_store(s);

    s = store_with_stock("A###A@@@2&&&1\n");
    cr_assert_eq(store_new_cart(s, "CART"), RES_OK);
    cr_assert_eq(store_cart_add(s, "CART", "A", 1, NULL), RES_OK);
    cr_assert_eq(handle_text_with_failure(s, "CHECKOUT CART\n", 1), LOOP_FUCK);
    free_store(s);

    s = store_with_stock("A###A@@@2&&&1\n");
    cr_assert_eq(handle_text_with_failure(s, "REPORT\n", 1), LOOP_FUCK);
    free_store(s);

    char *save_path = make_file("");
    s = store_with_stock("A###A@@@2&&&1\n");
    snprintf(command, sizeof(command), "SAVE %s\n", save_path);
    cr_assert_eq(handle_text_with_failure(s, command, 1), LOOP_FUCK);
    free_store(s);

    char *load_path = make_file("NEXT_BATCH 2\nPRODUCTS 1\nA 10\nAlpha\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nA 1 1 1\n");
    s = new_store();
    snprintf(command, sizeof(command), "LOAD %s\n", load_path);
    cr_assert_eq(handle_text_with_failure(s, command, 1), LOOP_FUCK);
    free_store(s);

    unlink(stock_path);
    unlink(save_path);
    unlink(load_path);
    free(stock_path);
    free(save_path);
    free(load_path);
}

Test(command_internal, invalid_import_and_promotion_are_rejected) {
    char *broken_path = make_file("malformed\n");
    struct Store *s = new_store();
    char command[512];
    snprintf(command, sizeof(command), "IMPORT %s\n", broken_path);
    cr_assert_eq(handle_text(s, command), LOOP_FUCK);
    free_store(s);
    unlink(broken_path);
    free(broken_path);
}

Test(command_internal, invalid_promotion_is_rejected) {
    struct Store *s = store_with_stock("A###A@@@1&&&1\n");
    cr_assert_eq(handle_text(s, "PROMO A 1 A 50\n"), LOOP_FUCK);
    free_store(s);
}
