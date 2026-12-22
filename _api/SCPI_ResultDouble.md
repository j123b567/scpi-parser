---
title: SCPI_ResultDouble()
category: results
order: 440
---

```c
size_t
SCPI_ResultDouble(
    scpi_t * context,
    double val);
```

Write floating point number with up to 15 significant digits, e.g. `1.5E-09`. Returns number of bytes written.

Infinity, negative infinity and NaN are written as `9.9E+37`, `-9.9E+37` and `9.91E+37`. Finite values are limited to ±9.9E+37.
