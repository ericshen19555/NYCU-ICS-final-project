#pragma once

struct Gift;
struct Prod;  // prod.h

struct Gift *new_gift();
void free_gift(struct Gift *gift);

enum Result gift_update(struct Gift *gift, const struct Prod *prod);
void gift_reset(struct Gift *gift);
struct Prod *gift_take(struct Gift *gift);
