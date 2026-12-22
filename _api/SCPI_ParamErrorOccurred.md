---
title: SCPI_ParamErrorOccurred()
category: parameters_ex
order: 210
---

```c
scpi_bool_t
SCPI_ParamErrorOccurred(
    scpi_t * context);
```

Return `TRUE` if an error was reported since the start of the current command. Use it to distinguish a missing optional parameter from an invalid one.

Usage example
---

```c
int32_t value;

if (!SCPI_ParamInt32(context, &value, FALSE)) {
    if (SCPI_ParamErrorOccurred(context)) {
        return SCPI_RES_ERR; /* invalid parameter */
    }
    value = 10; /* missing parameter, use default */
}
```
