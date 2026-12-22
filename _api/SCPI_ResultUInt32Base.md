---
title: SCPI_ResultUInt32Base()
category: results
order: 390
---

```c
size_t
SCPI_ResultUInt32Base(
    scpi_t * context,
    uint32_t val,
    int8_t base);
```

Write unsigned 32 bit integer in given `base`: 2 (`#B101`), 8 (`#Q17`), 10 or 16 (`#HFF`). Any other base is handled as 10. Returns number of bytes written.
