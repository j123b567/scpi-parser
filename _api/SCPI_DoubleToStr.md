---
title: SCPI_DoubleToStr()
category: results_helper
order: 690
---

```c
size_t
SCPI_DoubleToStr(
    double val,
    char * str,
    size_t len);
```

Convert 64 bit floating point number to string with up to 15 significant digits. `len` is the size of `str`. Returns number of characters written without the terminating NUL. Infinity and NaN are converted as in [`SCPI_ResultDouble()`]({{ site.baseurl }}/api/SCPI_ResultDouble).
