/*
 * GNU ld linker-script snippet for STM32H723.
 * Insert inside SECTIONS { ... }.
 * Confirm the memory region is named RAM_D1 in your own .ld file.
 */

.rtt_cb (NOLOAD) :
{
    . = ALIGN(32);
    KEEP(*(.rtt_cb))
    . = ALIGN(32);
} >RAM_D1

.rtt_buf (NOLOAD) :
{
    . = ALIGN(32);
    KEEP(*(.rtt_buf))
    . = ALIGN(32);
} >RAM_D1

/*
 * Inspect the MAP file after linking.
 * NOLOAD sections are not initialized from Flash.
 * Call SEGGER_RTT_Init() before the first other RTT API.
 * This snippet only controls placement; it does not configure MPU/Cache.
 */
