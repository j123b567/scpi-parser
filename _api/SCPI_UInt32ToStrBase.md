---
title: SCPI_UInt32ToStrBase()
category: results_helper
order: 650
---

```c
size_t
SCPI_UInt32ToStrBase(
    uint32_t val,
    char * str,
    size_t len,
    int8_t base);
```

Convert unsigned 32 bit integer to string in `base` 2, 8, 10 or 16, without any prefix. `len` is the size of `str`. Returns number of characters written without the terminating NUL. If the result does not fit, it is cut and *not* NUL terminated.
