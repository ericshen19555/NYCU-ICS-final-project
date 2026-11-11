#pragma once
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "errors.h"

typedef enum {
    CMD_IMPORT, 
    CMD_PRICE, 
    CMD_PROMO, 
    CMD_CART, 
    CMD_ADD, 
    CMD_CHECKOUT, 
    CMD_QUERY, 
    CMD_REPORT, 
    CMD_SAVE, 
    CMD_LOAD, 
    CMD_QUIT
} CommandId;

#ifndef GPERF_COMPILING
#include "command_hash.h"
#endif
