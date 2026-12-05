/* Autobanking across several translation units (MBC5, -autobank). */
#include <gb/gb.h>
#include <stdint.h>
#include "harness.h"
#include "bank_data.h"

void main(void) {
    uint8_t first, second;

    CHECK(BANK(bank_table_a) != BANK(bank_table_b));

    SWITCH_ROM(BANK(bank_table_a));
    first = bank_table_a[0];
    second = bank_table_a[1];
    CHECK(first == 0xA1u && second == 0xA2u);

    SWITCH_ROM(BANK(bank_table_b));
    first = bank_table_b[0];
    second = bank_table_b[1];
    CHECK(first == 0xB1u && second == 0xB2u);

    CHECK(bank_func_a() == 0x5Au);
    CHECK(bank_func_b() == 0xC3u);

    test_finish();
}
