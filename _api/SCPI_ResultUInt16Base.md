---
title: SCPI_ResultUInt16Base()
category: results
order: 360
---

```c
size_t
SCPI_ResultUInt16Base(
    scpi_t * context,
    uint16_t val,
    int8_t base);
```

Write unsigned 16 bit integer in given `base`: 2 (`#B101`), 8 (`#Q17`), 10 or 16 (`#HFF`). Any other base is handled as 10. Returns number of bytes written.
