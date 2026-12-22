---
title: SCPI_ResultError()
category: results
order: 500
---

```c
size_t
SCPI_ResultError(
    scpi_t * context,
    scpi_error_t * error);
```

Write error in the format of `SYSTem:ERRor?`, e.g. `-113,"Undefined header;FOO:BAR 1"`. Returns number of bytes written.

The description with device-dependent information is limited to 255 characters. See [`SCPI_ErrorPop()`]({{ site.baseurl }}/api/SCPI_ErrorPop) for an example.
