// The stack is at the top of main memory, below the banks at 0xC000.
#pragma output REGISTER_SP = 0xBFE0
#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE = 0
#pragma output CLIB_EXIT_STACK_SIZE = 1
// The code of a bank runs at 0xC000. Without this, its addresses have the bank
// number in bits 16 to 23, and z80asm warns "integer range" at each high byte.
#pragma define CRT_ORG_BANK_12 = 0xC000
#pragma define CRT_ORG_BANK_13 = 0xC000
