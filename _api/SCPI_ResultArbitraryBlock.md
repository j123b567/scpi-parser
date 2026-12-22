---
title: SCPI_ResultArbitraryBlock()
category: results
order: 510
---

```c
size_t
SCPI_ResultArbitraryBlock(
    scpi_t * context,
    const void * data,
    size_t len);
```

Write binary data as an arbitrary block of definite length, e.g. `#12AB`. Returns number of bytes written.

The length is at most 999999999 bytes. Longer data give -310 "System error".

Use [`SCPI_ResultArbitraryBlockHeader()`]({{ site.baseurl }}/api/SCPI_ResultArbitraryBlockHeader) if the data are not in one piece.
