---
title: SCPI_ParamIsNumber()
category: parameters_ex
order: 220
---

```c
scpi_bool_t
SCPI_ParamIsNumber(
    scpi_parameter_t * parameter,
    scpi_bool_t suffixAllowed);
```

Return `TRUE` if the parameter is a decimal or nondecimal number. A number with a suffix, e.g. `10.5 V`, is accepted only if `suffixAllowed` is `TRUE`.

See [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) for an example.
