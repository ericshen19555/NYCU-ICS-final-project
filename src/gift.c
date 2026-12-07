#include "common.h"
#include "gift.h"

#include "prod.h"

struct Gift {
    Money price_sub_unit_cost;
    struct Prod *prod;
};

