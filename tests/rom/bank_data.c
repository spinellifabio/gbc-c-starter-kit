/* Second autobanked translation unit for test_bank.c. */
#pragma bank 255

#include <gb/gb.h>
#include <stdint.h>
#include "bank_data.h"

/* Big enough that this file and test_bank_data2.c cannot share one 16 KB bank. */
BANKREF(bank_table_a)
const uint8_t bank_table_a[9000] = { 0xA1u, 0xA2u };

BANKREF(bank_func_a)
uint8_t bank_func_a(void) BANKED {
    return 0x5Au;
}
