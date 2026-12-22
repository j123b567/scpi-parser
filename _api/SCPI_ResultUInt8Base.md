---
title: SCPI_ResultUInt8Base()
category: results
order: 330
---

```c
size_t
SCPI_ResultUInt8Base(
    scpi_t * context,
    uint8_t val,
    int8_t base);
```

Write unsigned 8 bit integer in given `base`: 2 (`#B101`), 8 (`#Q17`), 10 or 16 (`#HFF`). Any other base is handled as 10. Returns number of bytes written.
