#include "common.h"
#include "store.h"

#include <string.h>
#include <stdlib.h>
#include "cart.h"
#include "prod.h"
#include "gift.h"
#include "utils.h"
#include "batch.h"
#include "promotion.h"
#include "valuation.h"
#include "data_struct/map.h"
#include "data_struct/vector.h"

#define MAX_LINE_LEN 128
#define MAX_LINE_SIZ (MAX_LINE_LEN + 2)

#define EAT_HEADER(str) do {                                        \
    char *_tok = strtok_r(NULL, SPACES, &tok_state);                \
    if (NULL_then_fuck((_tok), FUCK_INPUT_LINE)) return RES_FUCK;   \
    if (strcmp((_tok), (str))) {                                    \
        FUCKING(FUCK_INPUT_LINE);                                   \
        return RES_FUCK;                                            \
    }                                                               \
} while (0)

#define PARSE_ARG() ({                                                  \
    char *_tok = strtok_r(NULL, SPACES, &tok_state);                    \
    if (NULL_then_fuck((_tok), FUCK_INPUT_ARGUMENT)) return RES_FUCK;   \
    _tok;                                                               \
})

struct Store {
    size_t next_batch_id;
    struct Promo *promo;
    struct Map   *carts;  // Map[cid*, cart*]
    struct Map   *prods;  // Map[pid*, prod*]
    struct Gift  *gift;   // Vector -> Heap
    struct Valuation val;
};

struct Store *new_store(void) {
    struct Store *store = malloc(sizeof(struct Store));
    struct Promo *promo = new_promo();
    struct Map   *carts = new_map(sizeof(char *), sizeof(struct Cart *), cart_hash_cid, cart_equal_cid, NULL, free_cart_cb);
    struct Map   *prods = new_map(sizeof(char *), sizeof(struct Prod *), prod_hash_pid, prod_equal_pid, NULL, free_prod_cb);
    struct Gift  *gift  = new_gift();
    if (store == NULL || promo == NULL || carts == NULL || prods == NULL || gift == NULL) {
        free(store);
        free_promo(promo);
        free_map(carts);
        free_map(prods);
        free_gift(gift);
        return NULL;
    }
    *store = (struct Store){
        .next_batch_id = 1,
        .promo = promo,
        .carts = carts,
        .prods = prods,
        .gift  = gift,
        .val   = {0}
    };
    return store;
}

void free_store(struct Store *store) {
    if (store == NULL) return;
    free_promo(store->promo);
    free_map(store->carts);
    free_map(store->prods);
    free_gift(store->gift);
    free(store);
}

static enum Result store_gift_update(struct Gift *gift, const struct Prod *prod) {
    enum Result gift_res = gift_update(gift, prod);
    if (gift_res == RES_FUCK) return RES_FUCK;  // fucking OOM in gift_update
    assert(gift_res == RES_OK || !prod_available(prod, 1));
    return RES_OK;
}

// when prod not found, insert if name is given (not NULL) else FUCK_LOAD_BATCH_NO_PROD
static enum Result store_add_batch(struct Store *store, const char *pid, const char *name, size_t qty, Money cost, size_t *next_batch_id_ptr) {
    assert(store != NULL);
    assert(pid != NULL);
    struct Map *prods = store->prods;
    struct Prod *prod = find_prod(prods, pid);
    if (prod == NULL) {
        if (NULL_then_fuck(name, FUCK_LOAD_BATCH_NO_PROD)) return RES_FUCK;
        prod = new_prod(pid, name);
        if (NULL_then_fuck(prod, FUCK_OOM)) return RES_FUCK;
        const char *new_prod_id = prod_id(prod);
        if (NULL_then_fuck(map_insert(prods, &new_prod_id, &prod), FUCK_OOM)) {
            free_prod(prod);
            return RES_FUCK;
        }
    }
    if (qty == 0) {
        FUCKING(FUCK_ZERO_QTY);
        return RES_FUCK;
    }
    struct Batch *batch = new_batch(next_batch_id_ptr, qty, cost);
    if (NULL_then_fuck(batch, FUCK_OOM)) return RES_FUCK;
    enum Result prod_res = prod_add_batch(prod, batch);
    if (prod_res == RES_FUCK) {  // fucking OOM in prod_add_batch
        free_batch(batch);  // ownership transfer failed
        return RES_FUCK;
    }
    assert(prod_res == RES_OK);
    if (store_gift_update(store->gift, prod) == RES_FUCK) return RES_FUCK;
    return RES_OK;
}

enum Result store_import(struct Store *store, FILE *fp, size_t *out_batch_count) {
    assert(store != NULL);
    assert(fp != NULL);
    size_t batch_count = 0;
    char file_line[MAX_LINE_SIZ];
    while (readline(file_line, MAX_LINE_SIZ, fp)) {
        size_t len = strlen(file_line);
        if (len == 0) {
            FUCKING(FUCK_EMPTY_STOCK_LINE);
            return RES_FUCK;
        }
        char *sep = NULL;
        char *pid = file_line;
        if (NULL_then_fuck(sep = strstr(pid, "###"), FUCK_NO_DELIM)) return RES_FUCK;
        *sep = '\0';
        char *name = sep + 3;
        if (NULL_then_fuck(sep = strstr(name, "@@@"), FUCK_NO_DELIM)) return RES_FUCK;
        *sep = '\0';
        char *qty_str = sep + 3;
        if (NULL_then_fuck(sep = strstr(qty_str, "&&&"), FUCK_NO_DELIM)) return RES_FUCK;
        *sep = '\0';
        char *cost_str = sep + 3;

        size_t qty = qty_from_str(qty_str);
        Money cost = price_from_str(cost_str);
        enum Result batch_res = store_add_batch(store, pid, name, qty, cost, &store->next_batch_id);
        if (batch_res == RES_FUCK) return RES_FUCK;
        assert(batch_res == RES_OK);
        ++batch_count;
    }
    if (out_batch_count != NULL) {
        *out_batch_count = batch_count;
    }
    return RES_OK;
}

enum Result store_prod_price(struct Store *store, const char *pid, Money price) {
    assert(store != NULL);
    assert(pid != NULL);
    struct Prod *prod = find_prod(store->prods, pid);
    if (NULL_then_err(prod, ERR_NO_PROD)) return RES_ERR;
    prod_set_price(prod, price);
    if (store_gift_update(store->gift, prod) == RES_FUCK) return RES_FUCK;
    return RES_OK;
}

enum Result store_update_promo(struct Store *store, const char *Aid, size_t N, const char *Bid, Percent P) {
    assert(store != NULL);
    assert(Aid != NULL);
    assert(Bid != NULL);
    if (prod_equal_pid(&Aid, &Bid)) {
        FUCKING(FUCK_PROMO_SAME_PROD);
        return RES_FUCK;
    }
    struct Prod *A = find_prod(store->prods, Aid);
    struct Prod *B = find_prod(store->prods, Bid);
    if (NULL_then_fuck(A, FUCK_PROMO_NO_PROD)) return RES_FUCK;
    if (NULL_then_fuck(B, FUCK_PROMO_NO_PROD)) return RES_FUCK;
    if (!(1 <= P && P <= 99)) {
        FUCKING(FUCK_INPUT_ARGUMENT);
        return RES_FUCK;
    }
    promo_set(store->promo, A, N, B, P);
    return RES_OK;
}

enum Result store_new_cart(struct Store *store, const char *cid) {
    assert(store != NULL);
    assert(cid != NULL);
    if (find_cart(store->carts, cid) != NULL) {
        FUCKING(FUCK_EXISTING_CID);
        return RES_FUCK;
    }
    struct Cart *cart = new_cart(cid, prod_hash_pid, prod_equal_pid);
    if (cart == NULL) return RES_FUCK;  // fucking in new_cart
    const char *new_cart_id = cart_id(cart);
    struct MapEntry *cart_entry = map_assign(store->carts, &new_cart_id, &cart);
    if (NULL_then_fuck(cart_entry, FUCK_OOM)) {
        free_cart(cart);
        return RES_FUCK;
    }
    return RES_OK;
}

enum Result store_cart_add(struct Store *store, const char *cid, const char *pid, size_t qty, size_t *out_qty) {
    assert(store != NULL);
    assert(cid != NULL);
    assert(pid != NULL);
    assert(qty != 0);
    struct Cart *cart = find_cart(store->carts, cid);
    if (NULL_then_err(cart, ERR_NO_CART)) return RES_ERR;
    struct Prod *prod = find_prod(store->prods, pid);
    if (NULL_then_err(prod, ERR_NO_PROD)) return RES_ERR;
    if (!cart_add(cart, prod_id(prod), qty, out_qty)) return RES_FUCK;  // fucking OOM in cart_add
    return RES_OK;
}

static bool checkout_check_prod_cb(const char *pid, size_t qty, void *ctx) {
    (void)ctx;
    const struct Prod *prod = prod_from_id(pid);
    assert(prod != NULL);
    return prod_validate(prod, qty);  // erring in prod_validate
}

struct CheckoutPriceCtx {
    Money total;
    const struct PromoCtx *promo_ctx;
};

static bool checkout_price_prod_cb(const char *pid, size_t qty, void *vctx) {
    const struct Prod *prod = prod_from_id(pid);
    assert(prod != NULL);
    struct CheckoutPriceCtx *price_ctx = vctx;
    Money price = prod_price(prod);
    Percent pct = promo_get_pct(price_ctx->promo_ctx, prod);
    Money subtotal = calc_subtotal(price, qty, pct);
    if (pct == 100) {
        printf("  %s x%zu @%" PRIMoney " = %" PRIMoney "\n", pid, qty, price, subtotal);
    } else {
        printf("  %s x%zu @%" PRIMoney " *%" PRIPercent "%% = %" PRIMoney "\n", pid, qty, price, pct, subtotal);
    }
    price_ctx->total += subtotal;
    return true;
}

struct CheckoutStockCtx {
    Money cost;
    struct Gift *gift;
};

static bool checkout_take_stock_cb(const char *pid, size_t qty, void *vctx) {
    struct Prod *prod = prod_from_id(pid);
    assert(prod != NULL);
    struct CheckoutStockCtx *ctx = vctx;
    ctx->cost += prod_take_batch_qty(prod, qty);
    if (store_gift_update(ctx->gift, prod) == RES_FUCK) return false;
    return true;
}

enum Result store_cart_checkout(struct Store *store, const char *cid) {
    assert(store != NULL);
    assert(cid != NULL);
    enum Result res;
    struct Cart *cart = find_cart(store->carts, cid);
    if (NULL_then_err(cart, ERR_NO_CART)) return RES_ERR;
    struct PromoCtx *promo_ctx = promo_get_ctx(store->promo, cart);
    if (NULL_then_fuck(promo_ctx, FUCK_OOM)) {
        res = RES_FUCK;
        goto cleanup;
    }

    // Sort
    cart_sort_entries(cart, prod_cmp_pid);

    // Check
    if (!cart_foreach(cart, checkout_check_prod_cb, NULL)) {
        res = RES_ERR;  // erring in checkout_check_prod_cb
        goto cleanup;
    }

    printf("RECEIPT %s\n", cart_id(cart));

    // Price
    struct CheckoutPriceCtx price_ctx = {
        .total = 0,
        .promo_ctx = promo_ctx,
    };
    cart_foreach(cart, checkout_price_prod_cb, &price_ctx);  // print product lines
    Money total = price_ctx.total;

    // Take stock
    struct CheckoutStockCtx stock_ctx = {
        .cost = 0,
        .gift = store->gift
    };
    if (!cart_foreach(cart, checkout_take_stock_cb, &stock_ctx)) {
        res = RES_FUCK;  // fucking OOM in checkout_take_stock_cb-store_gift_update
        goto cleanup;
    }
    Money cost = stock_ctx.cost;

    printf("TOTAL %" PRIMoney "\n", total);
    printf("COST %"  PRIMoney "\n", cost);

    // Gift
    size_t expected_gift = total / 1000;
    size_t got_gift = 0;
    Money gift_cost = 0;
    while (got_gift < expected_gift) {
        struct Prod *prod = gift_take(store->gift);
        if (prod == NULL) break;  // no more gift
        Money unit_cost = prod_oldest_batch_cost(prod);
        printf("GIFT %s @%" PRIMoney "\n", prod_id(prod), unit_cost);
        gift_cost += prod_take_batch_qty(prod, 1);
        if (store_gift_update(store->gift, prod) == RES_FUCK) {
            res = RES_FUCK;  // fucking OOM in store_gift_update
            goto cleanup;
        }
        ++got_gift;
    }
    if (got_gift == 0) {
        puts("GIFT none");
    }
    if (got_gift < expected_gift) {
        printf("GIFT_SHORT %zu\n", expected_gift - got_gift);
    }

    Money profit = total - cost - gift_cost;
    printf("PROFIT %" PRIMoney "\n", profit);

    val_record(&store->val, total, cost, gift_cost);

    res = RES_OK;
cleanup:
    free_promoctx(promo_ctx);
    map_erase(store->carts, &cid);
    return res;
}

enum Result store_prod_query(struct Store *store, const char *pid) {
    assert(store != NULL);
    assert(pid != NULL);
    struct Prod *prod = find_prod(store->prods, pid);
    if (NULL_then_err(prod, ERR_NO_PROD)) return RES_ERR;
    prod_query(prod);
    return RES_OK;
}

static struct Vector *store_sorted_pid(struct Map *prods) {
    struct Vector *vec = new_vector(sizeof(const char *), NULL);
    if (vec == NULL) return NULL;
    if (!vector_reserve(vec, map_size(prods))) {
        free_vector(vec);
        return NULL;
    }
    for (const struct MapEntry *entry = map_begin(prods); entry != map_end(prods); entry = map_entry_next(prods, entry)) {
        const char *pid = *(const char **)map_entry_key(prods, entry);
        vector_push_back(vec, &pid);
    }
    if (!vector_empty(vec)) {
        qsort(vector_data(vec), vector_size(vec), sizeof(const char *), prod_cmp_pid);
    }
    return vec;
}

enum Result store_report(struct Store *store) {
    assert(store != NULL);
    puts("REPORT");
    struct Vector *pids = store_sorted_pid(store->prods);
    if (NULL_then_fuck(pids, FUCK_OOM)) return RES_FUCK;
    for (const char **ptr = vector_begin(pids); ptr != vector_end(pids); ++ptr) {
        const char *pid = *ptr;
        const struct Prod *prod = prod_from_id(pid);
        if (prod_stock(prod) > 0) {
            printf("  %s stock=%zu value=%" PRIMoney "\n", pid, prod_stock(prod), prod_value(prod));
        }
    }
    printf("REVENUE %"  PRIMoney "\n", val_revenue(&store->val));
    printf("COGS %"     PRIMoney "\n", val_cogs(&store->val));
    printf("GIFTCOST %" PRIMoney "\n", val_gift_cost(&store->val));
    printf("PROFIT %"   PRIMoney "\n", val_profit(&store->val));
    free_vector(pids);
    return RES_OK;
}

enum Result store_save(const struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    fprintf(fp, "NEXT_BATCH %zu\n", store->next_batch_id);
    fprintf(fp, "PRODUCTS %zu\n", map_size(store->prods));
    struct Vector *pids = store_sorted_pid(store->prods);
    if (NULL_then_fuck(pids, FUCK_OOM)) return RES_FUCK;
    size_t remaining_batch = 0;
    for (const char **ptr = vector_begin(pids); ptr != vector_end(pids); ++ptr) {
        const char *pid = *ptr;
        const struct Prod *prod = prod_from_id(pid);
        fprintf(fp, "%s %" PRIMoney "\n%s\n", pid, prod_price(prod), prod_name(prod));
        remaining_batch += prod_batch_count(prod);
    }
    promo_save(store->promo, fp);
    fprintf(fp, "TOTALS %" PRIMoney " %" PRIMoney " %" PRIMoney "\n", val_revenue(&store->val), val_cogs(&store->val), val_gift_cost(&store->val));
    fprintf(fp, "BATCHES %zu\n", remaining_batch);
    for (const char **ptr = vector_begin(pids); ptr != vector_end(pids); ++ptr) {
        const char *pid = *ptr;
        const struct Prod *prod = prod_from_id(pid);
        prod_save_batch(prod, fp);
    }

    free_vector(pids);
    if (ferror(fp) != 0) {
        ERRING(ERR_FILE_OPEN);
        return RES_ERR;
    }
    return RES_OK;
}

static void store_reset(struct Store *store) {
    store->next_batch_id = 1;
    promo_reset(store->promo);
    map_clear(store->carts);
    map_clear(store->prods);
    gift_reset(store->gift);
    store->val = (struct Valuation){0};
}

enum Result store_load(struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    store_reset(store);  // there won't be any error, only fucks

    char file_line[MAX_LINE_SIZ * 2];  // buffer double lined product
    char *tok_state = file_line;

    if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
    tok_state = file_line;
    EAT_HEADER("NEXT_BATCH");
    char *next_batch_id_str = PARSE_ARG();
    if (not_eol_then_fuck(tok_state)) return RES_FUCK;
    store->next_batch_id = qty_from_str(next_batch_id_str);  // TODO: refactor, more percise function (?)

    if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
    tok_state = file_line;
    EAT_HEADER("PRODUCTS");
    char *product_count_str = PARSE_ARG();
    if (not_eol_then_fuck(tok_state)) return RES_FUCK;
    size_t product_count = qty_from_str(product_count_str);
    while (product_count) {
        if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
        tok_state = file_line;
        char *pid = PARSE_ARG(), *price_str = PARSE_ARG();
        if (not_eol_then_fuck(tok_state)) return RES_FUCK;

        if (no_readline_then_fuck(file_line + MAX_LINE_SIZ, MAX_LINE_SIZ, fp)) return RES_FUCK;
        char *name = file_line + MAX_LINE_SIZ;

        if (find_prod(store->prods, pid) != NULL) {
            FUCKING(FUCK_EXISTING_PID);
            return RES_FUCK;
        }
        struct Prod *prod = new_prod(pid, name);
        if (NULL_then_fuck(prod, FUCK_OOM)) return RES_FUCK;
        const char *new_prod_id = prod_id(prod);
        if (NULL_then_fuck(map_insert(store->prods, &new_prod_id, &prod), FUCK_OOM)) {
            free_prod(prod);
            return RES_FUCK;
        }
        Money price = price_from_str(price_str);
        if (price != -1) {
            enum Result price_res = store_prod_price(store, pid, price);  // TODO: need internal function
            // prods have no stock yet, and will never trigger gift update thus return RES_FUCK
            (void)price_res;
            assert(price_res == RES_OK);  // expected no ERR
        }

        --product_count;
    }

    if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
    tok_state = file_line;
    EAT_HEADER("PROMO");
    char *has_promo_str = PARSE_ARG();
    if (not_eol_then_fuck(tok_state)) return RES_FUCK;
    if (has_promo_str[1] != '\0' || (has_promo_str[0] != '0' && has_promo_str[0] != '1')) {
        FUCKING(FUCK_INPUT_ARGUMENT);
        return RES_FUCK;
    }
    if (has_promo_str[0] == '1') {
        if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
        tok_state = file_line;
        char *Aid = PARSE_ARG(), *N_str = PARSE_ARG(), *Bid = PARSE_ARG(), *P_str = PARSE_ARG();
        if (not_eol_then_fuck(tok_state)) return RES_FUCK;
        size_t N = qty_from_str(N_str);
        Percent P = strtol(P_str, NULL, 10);  // TODO: proper convert function
        enum Result promo_res = store_update_promo(store, Aid, N, Bid, P);
        if (promo_res == RES_FUCK) return RES_FUCK;
    }

    if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
    tok_state = file_line;
    EAT_HEADER("TOTALS");
    char *revenue_str = PARSE_ARG(), *cogs_str = PARSE_ARG(), *gift_cost_str = PARSE_ARG();
    if (not_eol_then_fuck(tok_state)) return RES_FUCK;
    Money revenue   = price_from_str(revenue_str);
    Money cogs      = price_from_str(cogs_str);
    Money gift_cost = price_from_str(gift_cost_str);
    val_record(&store->val, revenue, cogs, gift_cost);

    if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
    tok_state = file_line;
    EAT_HEADER("BATCHES");
    char *batch_count_str = PARSE_ARG();
    size_t batch_count = qty_from_str(batch_count_str);
    if (not_eol_then_fuck(tok_state)) return RES_FUCK;
    while (batch_count) {
        if (no_readline_then_fuck(file_line, MAX_LINE_SIZ, fp)) return RES_FUCK;
        tok_state = file_line;
        char *pid = PARSE_ARG(), *bid_str = PARSE_ARG(), *qty_str = PARSE_ARG(), *cost_str = PARSE_ARG();
        if (not_eol_then_fuck(tok_state)) return RES_FUCK;
        size_t bid = qty_from_str(bid_str);  // TODO: refactor, more percise function (?)
        size_t qty = qty_from_str(qty_str);
        Money cost = price_from_str(cost_str);
        enum Result batch_res = store_add_batch(store, pid, NULL, qty, cost, &bid);
        if (batch_res == RES_FUCK) return RES_FUCK;
        assert(batch_res == RES_OK);
        --batch_count;
    }

    return RES_OK;
}
