---
title: SCPI_ParamToUInt32()
category: parameters_ex
order: 240
---

```c
scpi_bool_t
SCPI_ParamToUInt32(
    scpi_t * context,
    scpi_parameter_t * parameter,
    uint32_t * value);
```

Convert parameter read by [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) to unsigned 32 bit integer.

A decimal number is rounded to the nearest integer. A value out of the range of the type gives -222 "Data out of range".

A suffix is ignored. If the parameter is not a number, the result is `FALSE` and *no error is reported*, so check the type by [`SCPI_ParamIsNumber()`]({{ site.baseurl }}/api/SCPI_ParamIsNumber) first.

See [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) for an example.
