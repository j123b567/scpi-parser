---
title: SCPI_ParamToFloat()
category: parameters_ex
order: 270
---

```c
scpi_bool_t
SCPI_ParamToFloat(
    scpi_t * context,
    scpi_parameter_t * parameter,
    float * value);
```

Convert parameter read by [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) to floating point (32 bit) number.

Values beyond ±9.9E+37 give -222 "Data out of range".

A suffix is ignored. If the parameter is not a number, the result is `FALSE` and *no error is reported*, so check the type by [`SCPI_ParamIsNumber()`]({{ site.baseurl }}/api/SCPI_ParamIsNumber) first.

See [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) for an example.
