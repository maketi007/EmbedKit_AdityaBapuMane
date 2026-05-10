/*
 * ringbuf.c -- Embed Kit: Ring Buffer Implementation
 *
 * A circular (ring) buffer for uint8_t data with a fixed capacity of 8 bytes.
 *
 * Design note (Bonus):
 *   Instead of using (index % BUFFER_SIZE) to wrap head/tail, we use
 *   (index & (BUFFER_SIZE - 1)). This is valid ONLY when BUFFER_SIZE is a
 *   power of 2 (here: 8 = 2^3). The reason it is faster on MCUs:
 *   - The % operator compiles to a division instruction on most architectures.
 *   - Many microcontrollers (e.g. Cortex-M0, AVR) have NO hardware divider,
 *     so a division is emulated in software -- taking 20-100+ cycles.
 *   - A bitwise AND is a single 1-cycle instruction on every CPU.
 *   In a UART receive ISR that fires thousands of times per second, this
 *   difference is significant.
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* ── Constants ─────────────────────────────────────────────────── */
#define BUFFER_SIZE     8u          /* Must be a power of 2 for & trick */
#define BUFFER_MASK     (BUFFER_SIZE - 1u)

#define RB_OK           0
#define RB_ERR_FULL    -1
#define RB_ERR_EMPTY   -2

/* ── Data Structure ─────────────────────────────────────────────── */
typedef struct {
    uint8_t  data[BUFFER_SIZE];
    uint8_t  head;   /* next write index */
    uint8_t  tail;   /* next read index  */
    uint8_t  count;  /* number of bytes currently stored */
} RingBuf;

/* ── API ─────────────────────────────────────────────────────────── */

/* Initialise buffer to empty state */
void rb_init(RingBuf *rb)
{
    memset(rb->data, 0, sizeof(rb->data));
    rb->head  = 0;
    rb->tail  = 0;
    rb->count = 0;
}

/* Returns 1 if buffer is full, 0 otherwise */
int rb_is_full(const RingBuf *rb)
{
    return (rb->count == BUFFER_SIZE);
}

/* Returns 1 if buffer is empty, 0 otherwise */
int rb_is_empty(const RingBuf *rb)
{
    return (rb->count == 0);
}

/* Returns number of bytes currently stored */
uint8_t rb_count(const RingBuf *rb)
{
    return rb->count;
}

/*
 * Write one byte into the buffer.
 * Returns RB_OK on success, RB_ERR_FULL if buffer is full.
 * Never silently overwrites unread data.
 */
int rb_write(RingBuf *rb, uint8_t byte)
{
    if (rb_is_full(rb)) {
        return RB_ERR_FULL;
    }

    rb->data[rb->head] = byte;
    rb->head = (rb->head + 1u) & BUFFER_MASK;  /* wrap using bitwise AND */
    rb->count++;

    return RB_OK;
}

/*
 * Read one byte from the buffer.
 * Returns RB_OK on success, RB_ERR_EMPTY if buffer is empty.
 * Never returns garbage data.
 */
int rb_read(RingBuf *rb, uint8_t *out)
{
    if (rb_is_empty(rb)) {
        return RB_ERR_EMPTY;
    }

    *out = rb->data[rb->tail];
    rb->tail = (rb->tail + 1u) & BUFFER_MASK;  /* wrap using bitwise AND */
    rb->count--;

    return RB_OK;
}

/* ── Demo ────────────────────────────────────────────────────────── */
int main(void)
{
    RingBuf rb;
    rb_init(&rb);

    uint8_t byte;
    int     result;

    printf("=== Embed Kit: Ring Buffer Demo ===\n\n");

    /* ── Step 1: Write 8 bytes ─────────────────────────────────── */
    printf("-- Step 1: Write 8 bytes --\n");
    uint8_t fill_bytes[] = {0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48};

    for (int i = 0; i < 8; i++) {
        result = rb_write(&rb, fill_bytes[i]);
        if (result == RB_OK) {
            printf("[WRITE] 0x%02X -> OK (count=%u)%s\n",
                   fill_bytes[i],
                   rb_count(&rb),
                   rb_is_full(&rb) ? " FULL" : "");
        }
    }

    /* ── Step 2: Attempt overflow write ────────────────────────── */
    printf("\n-- Step 2: Try to write when full --\n");
    result = rb_write(&rb, 0x99);
    if (result == RB_ERR_FULL) {
        printf("[WRITE] 0x99 -> FAIL (buffer full)\n");
    }

    /* ── Step 3: Read 3 bytes ───────────────────────────────────── */
    printf("\n-- Step 3: Read 3 bytes --\n");
    for (int i = 0; i < 3; i++) {
        result = rb_read(&rb, &byte);
        if (result == RB_OK) {
            printf("[READ]  -> 0x%02X (count=%u)\n", byte, rb_count(&rb));
        }
    }

    /* ── Step 4: Write 3 new bytes (reuse freed slots) ─────────── */
    printf("\n-- Step 4: Write 3 new bytes (wrap-around reuse) --\n");
    uint8_t new_bytes[] = {0x49, 0x4A, 0x4B};

    for (int i = 0; i < 3; i++) {
        result = rb_write(&rb, new_bytes[i]);
        if (result == RB_OK) {
            printf("[WRITE] 0x%02X -> OK (count=%u)%s\n",
                   new_bytes[i],
                   rb_count(&rb),
                   rb_is_full(&rb) ? " FULL" : "");
        }
    }

    /* ── Step 5: Read all remaining 8 bytes ─────────────────────── */
    printf("\n-- Step 5: Read all 8 remaining bytes --\n");
    while (!rb_is_empty(&rb)) {
        result = rb_read(&rb, &byte);
        if (result == RB_OK) {
            printf("[READ]  -> 0x%02X (count=%u)%s\n",
                   byte,
                   rb_count(&rb),
                   rb_is_empty(&rb) ? " EMPTY" : "");
        }
    }

    /* ── Step 6: Attempt read from empty buffer ─────────────────── */
    printf("\n-- Step 6: Try to read when empty --\n");
    result = rb_read(&rb, &byte);
    if (result == RB_ERR_EMPTY) {
        printf("[READ]  (empty) -> FAIL (buffer empty)\n");
    }

    printf("\n=== Demo complete ===\n");
    return 0;
}
