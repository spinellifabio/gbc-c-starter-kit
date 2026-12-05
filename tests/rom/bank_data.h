#ifndef BANK_DATA_H
#define BANK_DATA_H

#include <gb/gb.h>
#include <stdint.h>

extern const uint8_t bank_table_a[9000];
BANKREF_EXTERN(bank_table_a)
extern const uint8_t bank_table_b[9000];
BANKREF_EXTERN(bank_table_b)

uint8_t bank_func_a(void) BANKED;
BANKREF_EXTERN(bank_func_a)
uint8_t bank_func_b(void) BANKED;
BANKREF_EXTERN(bank_func_b)

#endif /* BANK_DATA_H */
