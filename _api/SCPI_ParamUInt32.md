---
title: SCPI_ParamUInt32()
category: parameters
order: 20
---

```c
scpi_bool_t
SCPI_ParamUInt32(
    scpi_t * context,
    uint32_t * value,
    scpi_bool_t mandatory);
```

Read unsigned 32 bit integer parameter.

Accepts decimal and nondecimal (`#H`, `#Q`, `#B`) numbers. A decimal number is rounded to the nearest integer, e.g. `2.6` is 3 and `1e1` is 10. A value out of the range of the type gives -222 "Data out of range".

A suffix gives -138 "Suffix not allowed", data of other type -104 "Data type error". `value` is changed only on success.

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.
