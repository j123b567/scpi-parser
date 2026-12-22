---
title: SCPI_ParamDouble()
category: parameters
order: 60
---

```c
scpi_bool_t
SCPI_ParamDouble(
    scpi_t * context,
    double * value,
    scpi_bool_t mandatory);
```

Read floating point (64 bit) parameter.

Accepts decimal and nondecimal (`#H`, `#Q`, `#B`) numbers. Values beyond ±9.9E+37 give -222 "Data out of range". Character data like `MINimum` or `INFinity` are not accepted, use [`SCPI_ParamNumber()`]({{ site.baseurl }}/api/SCPI_ParamNumber) for them.

A suffix gives -138 "Suffix not allowed", data of other type -104 "Data type error". `value` is changed only on success.

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.
