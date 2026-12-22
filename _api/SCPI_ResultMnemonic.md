---
title: SCPI_ResultMnemonic()
category: results
order: 470
---

```c
size_t
SCPI_ResultMnemonic(
    scpi_t * context,
    const char * data);
```

Write NUL terminated string without quotes. Returns number of bytes written.

Use it for character data and preformatted values, e.g. from [`SCPI_NumberToStr()`]({{ site.baseurl }}/api/SCPI_NumberToStr).
