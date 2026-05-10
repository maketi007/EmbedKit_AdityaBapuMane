# EmbedKit_AdityaBapuMane

Embedded C Utility Library — Fresher Assignment  
**Embed Square Solutions Pvt. Ltd.**

---

## Author

**Aditya Bapu Mane**

---

## Modules

| File | Description |
|------|-------------|
| `ringbuf.c` | Circular (ring) buffer for `uint8_t` data — FIFO queue with fixed 8-byte capacity, overflow/underflow protection, and bitwise-AND wrap optimisation |

---

## Build Instructions

**Requirements:** `gcc` with C99 support (Linux, macOS, or Windows via MinGW/WSL)

```bash
# Compile
gcc -Wall -std=c99 ringbuf.c -o ringbuf

# Run
./ringbuf
```

Produces **zero errors and zero warnings**.

---

## What it demonstrates

- Writing 8 bytes into the buffer one at a time
- Overflow protection (write to a full buffer returns an error, never corrupts data)
- Reading bytes back in FIFO order
- Wrap-around reuse of freed slots (true circular behaviour)
- Underflow protection (read from an empty buffer returns an error, never returns garbage)

---

## Bonus

`head` and `tail` indices are wrapped using bitwise AND (`& (BUFFER_SIZE - 1)`) instead of modulo (`% BUFFER_SIZE`). See the comment at the top of `ringbuf.c` for the full explanation of why this is faster on MCUs without a hardware divider, and why it requires `BUFFER_SIZE` to be a power of 2.
