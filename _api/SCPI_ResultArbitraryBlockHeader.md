---
title: SCPI_ResultArbitraryBlockHeader()
category: results
order: 520
---

```c
size_t
SCPI_ResultArbitraryBlockHeader(
    scpi_t * context,
    size_t len);
```

Write header of an arbitrary block with `len` bytes of data. Returns number of bytes written.

Exactly `len` bytes must follow by one or more calls of [`SCPI_ResultArbitraryBlockData()`]({{ site.baseurl }}/api/SCPI_ResultArbitraryBlockData), before any other result and before the end of the callback. Otherwise -310 "System error" is reported.

Usage example
---

```c
size_t i;

SCPI_ResultArbitraryBlockHeader(context, BLOCK_COUNT * BLOCK_SIZE);
for (i = 0; i < BLOCK_COUNT; i++) {
    readBlock(i, block);
    SCPI_ResultArbitraryBlockData(context, block, BLOCK_SIZE);
}
```
