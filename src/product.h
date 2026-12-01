#pragma once

struct Product;

struct Product *new_product(char *pid, char *name);
void product_set_price(struct Product *product, Price price);
