#pragma once

struct Gift;
struct Prod;  // prod.h

struct Gift *new_gift();
void free_gift(struct Gift *gift);

enum Result gift_update(struct Gift *gift, const struct Prod *prod);
struct Prod *gift_get(struct Gift *gift);
