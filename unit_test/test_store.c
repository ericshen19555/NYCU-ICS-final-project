#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "store.h"
#include "utils.h"
#include "fail_alloc.h"
#include "prod.h"
#include "batch.h"
#include "cart.h"
#include "gift.h"

static int capture_start(FILE **capture) {
    fflush(stdout);
    int old = dup(STDOUT_FILENO);
    cr_assert_geq(old, 0);
    *capture = tmpfile();
    cr_assert_not_null(*capture);
    cr_assert_eq(dup2(fileno(*capture), STDOUT_FILENO), STDOUT_FILENO);
    return old;
}

static char *capture_finish(FILE *capture, int old, char *out, size_t cap) {
    fflush(stdout);
    cr_assert_eq(dup2(old, STDOUT_FILENO), STDOUT_FILENO);
    close(old);
    rewind(capture);
    size_t n = fread(out, 1, cap - 1, capture);
    out[n] = '\0';
    fclose(capture);
    return out;
}

#define CAPTURE_BEGIN(fp, old) do { fp = NULL; old = capture_start(&fp); } while (0)
#define CAPTURE_END(fp, old, out) capture_finish(fp, old, out, sizeof(out))

static FILE *input(const char *text) {
    FILE *fp = tmpfile();
    cr_assert_not_null(fp);
    cr_assert_eq(fwrite(text, 1, strlen(text), fp), strlen(text));
    rewind(fp);
    return fp;
}

Test(store, spec_checkout_promotion_fifo_gift_and_save_load) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *stock = input("A###Alpha@@@2&&&100\nA###Alpha@@@3&&&200\nB###Beta@@@4&&&50\n");
    size_t count = 0;
    cr_assert_eq(store_import(s, stock, &count), RES_OK);
    fclose(stock);
    cr_assert_eq(count, 3);
    cr_assert_eq(store_prod_price(s, "A", 1000), RES_OK);
    cr_assert_eq(store_prod_price(s, "B", 300), RES_OK);
    cr_assert_eq(store_update_promo(s, "A", 2, "B", 50), RES_OK);
    cr_assert_eq(store_new_cart(s, "C"), RES_OK);
    size_t total = 0;
    cr_assert_eq(store_cart_add(s, "C", "B", 2, &total), RES_OK);
    cr_assert_eq(total, 2);
    cr_assert_eq(store_cart_add(s, "C", "A", 2, &total), RES_OK);
    FILE *capture;
    int old;
    char output[2048];
    CAPTURE_BEGIN(capture, old);
    cr_assert_eq(store_cart_checkout(s, "C"), RES_OK);
    CAPTURE_END(capture, old, output);
    cr_assert_str_eq(output,
        "RECEIPT C\n  A x2 @1000 = 2000\n  B x2 @300 *50% = 300\n"
        "TOTAL 2300\nCOST 300\nGIFT B @50\nGIFT B @50\nPROFIT 1900\n");
    CAPTURE_BEGIN(capture, old);
    cr_assert_eq(store_report(s), RES_OK);
    CAPTURE_END(capture, old, output);
    cr_assert(strstr(output, "REVENUE 2300\nCOGS 300\nGIFTCOST 100\nPROFIT 1900\n") != NULL);
    FILE *saved = tmpfile();
    cr_assert_not_null(saved);
    cr_assert_eq(store_save(s, saved), RES_OK);
    rewind(saved);
    struct Store *loaded = new_store();
    cr_assert_not_null(loaded);
    cr_assert_eq(store_load(loaded, saved), RES_OK);
    fclose(saved);
    CAPTURE_BEGIN(capture, old);
    cr_assert_eq(store_prod_query(loaded, "A"), RES_OK);
    CAPTURE_END(capture, old, output);
    cr_assert(strstr(output, "QUERY A Alpha price=1000 stock=3\n  #2 qty=3 cost=200\n") != NULL);
    free_store(loaded);
    free_store(s);
}

Test(store, spec_errors_and_sold_out_query) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    cr_assert_eq(store_prod_price(s, "absent", 1), RES_ERR);
    cr_assert_eq(store_new_cart(s, "C"), RES_OK);
    cr_assert_eq(store_cart_add(s, "C", "missing", 1, NULL), RES_ERR);
    FILE *stock = input("Z###Last@@@1&&&7\nA###First@@@1&&&2\n");
    cr_assert_eq(store_import(s, stock, NULL), RES_OK);
    fclose(stock);
    cr_assert_eq(store_new_cart(s, "E"), RES_OK);
    cr_assert_eq(store_cart_add(s, "E", "Z", 1, NULL), RES_OK);
    cr_assert_eq(store_cart_add(s, "E", "A", 1, NULL), RES_OK);
    FILE *capture;
    int old;
    char output[2048];
    CAPTURE_BEGIN(capture, old);
    cr_assert_eq(store_cart_checkout(s, "E"), RES_ERR);
    CAPTURE_END(capture, old, output);
    cr_assert_str_eq(output, "ERR NO_PRICE\n");
    cr_assert_eq(store_cart_checkout(s, "E"), RES_ERR);
    cr_assert_eq(store_prod_query(s, "A"), RES_OK);
    cr_assert_eq(store_prod_query(s, "nope"), RES_ERR);
    free_store(s);
}

Test(store, spec_import_empty_missing_delimiter_and_oversized_line) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    const char *cases[] = {"\n", "malformed\n", "X###name\n", "X###name@@@1\n", "X###name@@@qty&&&cost\n"};
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        FILE *fp = input(cases[i]);
        cr_assert_eq(store_import(s, fp, NULL), RES_FUCK);
        fclose(fp);
    }
    char *long_line = malloc(300);
    cr_assert_not_null(long_line);
    memset(long_line, 'q', 250);
    memcpy(long_line + 250, "###n@@@1&&&1\n", 14);
    FILE *fp = input(long_line);
    cr_assert_eq(store_import(s, fp, NULL), RES_FUCK);
    fclose(fp);
    free(long_line);
    free_store(s);
}

Test(utils, numeric_extremes_and_copy_boundaries) {
    cr_assert_eq(qty_from_str("18446744073709551616"), ULLONG_MAX);
    cr_assert_eq(price_from_str("2147483647"), INT_MAX);
    char d[4];
    cr_assert_eq(strlcpy(d, "abcd", sizeof(d)), 4);
    cr_assert_str_eq(d, "abc");
    cr_assert_eq(strlcpy(d, "", sizeof(d)), 0);
    cr_assert_str_eq(d, "");
    char z[1] = {'x'};
    cr_assert_eq(strlcpy(z, "long", 0), 4);
    cr_assert_eq(z[0], 'x');
    cr_assert(strlcpy_overflow_then_fuck(d, "longer-than-destination", sizeof(d)));
    cr_assert_not(strlcpy_overflow_then_fuck(d, "ok", sizeof(d)));
    FILE *empty = tmpfile();
    cr_assert_not_null(empty);
    cr_assert(no_readline_then_fuck(d, sizeof(d), empty));
    fclose(empty);
    char tokens[] = "one two";
    char *state = NULL;
    cr_assert_str_eq(strtok_r(tokens, SPACES, &state), "one");
    cr_assert(not_eol_then_fuck(state));
    cr_assert_not(not_eol_then_fuck(NULL));
}

Test(store, small_invalid_inputs_and_output_failures) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *zero = input("Z###Zero@@@0&&&1\n");
    cr_assert_eq(store_import(s, zero, NULL), RES_FUCK);
    fclose(zero);
    FILE *stock = input("A###Alpha@@@1&&&1\nB###Beta@@@1&&&2\n");
    cr_assert_eq(store_import(s, stock, NULL), RES_OK);
    fclose(stock);
    cr_assert_eq(store_update_promo(s, "A", 1, "A", 50), RES_FUCK);
    cr_assert_eq(store_update_promo(s, "A", 1, "missing", 50), RES_FUCK);
    cr_assert_eq(store_update_promo(s, "A", 1, "B", 0), RES_FUCK);
    cr_assert_eq(store_update_promo(s, "A", 1, "B", 100), RES_FUCK);
    FILE *full = fopen("/dev/full", "w");
    if (full != NULL) {
        setvbuf(full, NULL, _IONBF, 0);
        cr_assert_eq(store_save(s, full), RES_ERR);
        fclose(full);
    }
    FILE *bad_load_promo = input("NEXT_BATCH 1\nPRODUCTS 0\nPROMO 2\n");
    cr_assert_eq(store_load(s, bad_load_promo), RES_FUCK);
    fclose(bad_load_promo);
    FILE *bad_load_dup_pid = input("NEXT_BATCH 1\nPRODUCTS 2\npid -1\nname\npid -1\nname\n");
    cr_assert_eq(store_load(s, bad_load_dup_pid), RES_FUCK);
    fclose(bad_load_dup_pid);
    cr_assert_eq(store_new_cart(s, "C"), RES_OK);
    cr_assert_eq(store_new_cart(s, "C"), RES_FUCK);
    free_store(s);
}

Test(product_cart_gift, object_boundaries_and_stale_gift_candidates) {
    cr_assert_null(new_prod("1234567890123456", "N"));
    cr_assert_null(new_prod("P", "12345678901234567890123456789012"));
    cr_assert_null(new_cart("1234567890123456", prod_hash_pid, prod_equal_pid));
    struct Cart *cart = new_cart("C", prod_hash_pid, prod_equal_pid);
    cr_assert_not_null(cart);
    cr_assert_eq(cart_from_id(cart_id(cart)), cart);
    size_t count = 100;
    cr_assert(cart_add(cart, "P", 2, &count));
    cr_assert_eq(count, 2);
    cr_assert(cart_add(cart, "P", 3, NULL));
    cr_assert_eq(cart_query_qty(cart, "P"), 5);
    cr_assert_eq(cart_query_qty(cart, "missing"), 0);
    free_cart(cart);

    size_t next_id = 1;
    struct Prod *prod = new_prod("G", "Gift");
    cr_assert_not_null(prod);
    struct Batch *batch = new_batch(&next_id, 1, 4);
    cr_assert_not_null(batch);
    cr_assert_eq(prod_add_batch(prod, batch), RES_OK);
    prod_set_price(prod, 10);
    struct Gift *gift = new_gift();
    cr_assert_not_null(gift);
    cr_assert_eq(gift_update(gift, prod), RES_OK);
    prod_set_price(prod, 11);
    cr_assert_null(gift_take(gift));
    cr_assert_eq(gift_update(gift, prod), RES_OK);
    cr_assert_eq(gift_take(gift), prod);
    free_gift(gift);
    free_prod(prod);
    free_batch(NULL);
    free_cart(NULL);
    free_gift(NULL);
}

Test(store, oom_store_construction_failures_are_recoverable) {
    size_t failures = 0;
    for (size_t k = 1; k < 30; ++k) {
        fail_alloc_after(k);
        struct Store *s = new_store();
        fail_alloc_disable();
        if (s == NULL) {
            ++failures;
        } else {
            free_store(s);
            break;
        }
    }
    cr_assert_gt(failures, 0);
}

Test(store, oom_each_import_allocation_is_reported_and_safe_to_free) {
    size_t failed_allocations = 0;
    for (size_t k = 1; k < 40; ++k) {
        struct Store *s = new_store();
        cr_assert_not_null(s);
        FILE *fp = input("A###Alpha@@@2&&&1\n");
        fail_alloc_after(k);
        enum Result result = store_import(s, fp, NULL);
        fail_alloc_disable();
        fclose(fp);
        if (result == RES_OK) {
            free_store(s);
            break;
        }
        cr_assert_eq(result, RES_FUCK);
        ++failed_allocations;
        free_store(s);
    }
    cr_assert_gt(failed_allocations, 0);
}

Test(store, spec_load_without_promotion_and_with_sold_out_product) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *fp = input("NEXT_BATCH 42\nPRODUCTS 1\nX -1\nOnly Name\nPROMO 0\nTOTALS 0 0 0\nBATCHES 0\n");
    cr_assert_eq(store_load(s, fp), RES_OK);
    fclose(fp);
    FILE *capture;
    int old;
    char output[512];
    CAPTURE_BEGIN(capture, old);
    cr_assert_eq(store_prod_query(s, "X"), RES_OK);
    CAPTURE_END(capture, old, output);
    cr_assert_str_eq(output, "QUERY X Only Name price=none stock=0\n");
    free_store(s);
}

Test(store, checkout_without_available_gifts_reports_none_and_shortage) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *fp = input("A###Only@@@1&&&2\n");
    cr_assert_eq(store_import(s, fp, NULL), RES_OK);
    fclose(fp);
    cr_assert_eq(store_prod_price(s, "A", 1000), RES_OK);
    cr_assert_eq(store_new_cart(s, "C"), RES_OK);
    cr_assert_eq(store_cart_add(s, "C", "A", 1, NULL), RES_OK);
    FILE *capture;
    int old;
    char output[1024];
    CAPTURE_BEGIN(capture, old);
    cr_assert_eq(store_cart_checkout(s, "C"), RES_OK);
    CAPTURE_END(capture, old, output);
    cr_assert(strstr(output, "GIFT none\nGIFT_SHORT 1\n") != NULL);
    free_store(s);
}

Test(store, oom_checkout_report_and_save_failures) {
    size_t checkout_failures = 0;
    for (size_t k = 1; k < 20; ++k) {
        struct Store *s = new_store();
        cr_assert_not_null(s);
        FILE *fp = input("A###Alpha@@@3&&&1\nB###Beta@@@3&&&2\n");
        cr_assert_eq(store_import(s, fp, NULL), RES_OK);
        fclose(fp);
        cr_assert_eq(store_prod_price(s, "A", 1000), RES_OK);
        cr_assert_eq(store_prod_price(s, "B", 200), RES_OK);
        cr_assert_eq(store_new_cart(s, "C"), RES_OK);
        cr_assert_eq(store_cart_add(s, "C", "A", 1, NULL), RES_OK);
        cr_assert_eq(store_cart_add(s, "C", "B", 1, NULL), RES_OK);
        fail_alloc_after(k);
        enum Result result = store_cart_checkout(s, "C");
        fail_alloc_disable();
        if (result == RES_OK) {
            free_store(s);
            break;
        }
        cr_assert_eq(result, RES_FUCK);
        ++checkout_failures;
        free_store(s);
    }
    cr_assert_gt(checkout_failures, 0);

    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *fp = input("A###Alpha@@@1&&&1\n");
    cr_assert_eq(store_import(s, fp, NULL), RES_OK);
    fclose(fp);
    fail_alloc_after(2);
    cr_assert_eq(store_report(s), RES_FUCK);
    fail_alloc_disable();
    FILE *saved = tmpfile();
    cr_assert_not_null(saved);
    fail_alloc_after(2);
    cr_assert_eq(store_save(s, saved), RES_FUCK);
    fail_alloc_disable();
    fclose(saved);
    free_store(s);
}

Test(store, oom_cart_creation_and_load_allocations) {
    size_t cart_failures = 0;
    for (size_t k = 1; k < 20; ++k) {
        struct Store *s = new_store();
        cr_assert_not_null(s);
        fail_alloc_after(k);
        enum Result result = store_new_cart(s, "C");
        fail_alloc_disable();
        if (result == RES_OK) {
            free_store(s);
            break;
        }
        cr_assert_eq(result, RES_FUCK);
        ++cart_failures;
        free_store(s);
    }
    cr_assert_gt(cart_failures, 0);

    size_t load_failures = 0;
    for (size_t k = 1; k < 30; ++k) {
        struct Store *s = new_store();
        cr_assert_not_null(s);
        FILE *fp = input("NEXT_BATCH 2\nPRODUCTS 1\nP 4\nProduct\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nP 1 1 2\n");
        fail_alloc_after(k);
        enum Result result = store_load(s, fp);
        fail_alloc_disable();
        fclose(fp);
        if (result == RES_OK) {
            free_store(s);
            break;
        }
        cr_assert_eq(result, RES_FUCK);
        ++load_failures;
        free_store(s);
    }
    cr_assert_gt(load_failures, 0);
}

Test(store, oom_after_checkout_stock_take_is_reported) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    FILE *fp = input("A###A@@@2&&&1\nB###B@@@2&&&1\nC###C@@@2&&&1\nD###D@@@2&&&1\n");
    cr_assert_eq(store_import(s, fp, NULL), RES_OK);
    fclose(fp);
    const char *ids[] = {"A", "B", "C", "D"};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        const char *id = ids[i];
        cr_assert_eq(store_prod_price(s, id, 10), RES_OK);
    }
    cr_assert_eq(store_new_cart(s, "CART"), RES_OK);
    cr_assert_eq(store_cart_add(s, "CART", "A", 1, NULL), RES_OK);
    fail_alloc_after(2);
    cr_assert_eq(store_cart_checkout(s, "CART"), RES_FUCK);
    fail_alloc_disable();
    free_store(s);
}

Test(store, load_rejects_each_malformed_section_and_batch_reference) {
    const char *inputs[] = {
        "",
        "\n",
        "WRONG 1\n",
        "NEXT_BATCH\n",
        "NEXT_BATCH 1 extra\n",
        "NEXT_BATCH 1\nWRONG 0\n",
        "NEXT_BATCH 1\n\n",
        "NEXT_BATCH 1\nPRODUCTS\n",
        "NEXT_BATCH 1\nPRODUCTS 0 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 1\n",
        "NEXT_BATCH 1\nPRODUCTS 1\nP\n",
        "NEXT_BATCH 1\nPRODUCTS 1\n\n",
        "NEXT_BATCH 1\nPRODUCTS 1\nP 1 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 1\nP 1\n",
        "NEXT_BATCH 1\n",
        "NEXT_BATCH 1\nPRODUCTS 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nWRONG 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\n\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 2\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 10\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\n\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\nA 1\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\nA\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\nA 1 B\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\nA 1 B 50 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 1\nA 1 B 50\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nWRONG 0 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\n\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 0 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\n\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nAPPLE\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\n\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nP 1 1\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nP\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nP 1\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nP 1 1 1 extra\n",
        "NEXT_BATCH 1\nPRODUCTS 0\nPROMO 0\nTOTALS 0 0 0\nBATCHES 1\nP 1 0 1\n"
    };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i) {
        struct Store *s = new_store();
        cr_assert_not_null(s);
        FILE *fp = input(inputs[i]);
        cr_assert_eq(store_load(s, fp), RES_FUCK, "malformed case %zu", i);
        fclose(fp);
        free_store(s);
    }
}
