---
title: SCPI_ParamBool()
category: parameters
order: 70
---

```c
scpi_bool_t
SCPI_ParamBool(
    scpi_t * context,
    scpi_bool_t * value,
    scpi_bool_t mandatory);
```

Read boolean parameter: `ON`, `OFF` or a decimal number. The number is rounded to an integer, 0 is `FALSE`, any other value is `TRUE`.

Other character data give -224 "Illegal parameter value", other types -104 "Data type error".

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.
