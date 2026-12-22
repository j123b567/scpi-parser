---
title: SCPI_FloatToStr()
category: results_helper
order: 680
---

```c
size_t
SCPI_FloatToStr(
    float val,
    char * str,
    size_t len);
```

Convert 32 bit floating point number to string with up to 6 significant digits. `len` is the size of `str`. Returns number of characters written without the terminating NUL. Infinity and NaN are converted as in [`SCPI_ResultDouble()`]({{ site.baseurl }}/api/SCPI_ResultDouble).
