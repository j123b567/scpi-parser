---
title: SCPI_ResultUInt64Base()
category: results
order: 420
---

```c
size_t
SCPI_ResultUInt64Base(
    scpi_t * context,
    uint64_t val,
    int8_t base);
```

Write unsigned 64 bit integer in given `base`: 2 (`#B101`), 8 (`#Q17`), 10 or 16 (`#HFF`). Any other base is handled as 10. Returns number of bytes written.
