/* Third autobanked translation unit for test_bank.c. */
#pragma bank 255

#include <gb/gb.h>
#include <stdint.h>
#include "bank_data.h"

BANKREF(bank_table_b)
const uint8_t bank_table_b[9000] = { 0xB1u, 0xB2u };

BANKREF(bank_func_b)
uint8_t bank_func_b(void) BANKED {
    return 0xC3u;
}
