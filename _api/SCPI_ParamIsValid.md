---
title: SCPI_ParamIsValid()
category: parameters_ex
order: 200
---

```c
scpi_bool_t
SCPI_ParamIsValid(
    scpi_parameter_t * parameter);
```

Check `parameter` after [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) returned `FALSE`: `TRUE` means that an optional parameter is only missing, `FALSE` means that there was an error.
