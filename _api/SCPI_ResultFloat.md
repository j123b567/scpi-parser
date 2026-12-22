---
title: SCPI_ResultFloat()
category: results
order: 430
---

```c
size_t
SCPI_ResultFloat(
    scpi_t * context,
    float val);
```

Write floating point number with up to 6 significant digits, e.g. `1.5E-09`. Returns number of bytes written.

Infinity, negative infinity and NaN are written as `9.9E+37`, `-9.9E+37` and `9.91E+37`. Finite values are limited to ±9.9E+37.
