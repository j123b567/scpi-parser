---
title: SCPI_Int64ToStr()
category: results_helper
order: 660
---

```c
size_t
SCPI_Int64ToStr(
    int64_t val,
    char * str,
    size_t len);
```

Convert signed 64 bit integer to string in decimal base. `len` is the size of `str`. Returns number of characters written without the terminating NUL. If the result does not fit, it is cut and *not* NUL terminated.
