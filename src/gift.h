#pragma once

struct Gift;

struct Gift *new_gift();
void free_gift(struct Gift *gift);
void free_gift_cb(void *gift);
