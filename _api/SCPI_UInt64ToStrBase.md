---
title: SCPI_UInt64ToStrBase()
category: results_helper
order: 670
---

```c
size_t
SCPI_UInt64ToStrBase(
    uint64_t val,
    char * str,
    size_t len,
    int8_t base);
```

Convert unsigned 64 bit integer to string in `base` 2, 8, 10 or 16, without any prefix. `len` is the size of `str`. Returns number of characters written without the terminating NUL. If the result does not fit, it is cut and *not* NUL terminated.
