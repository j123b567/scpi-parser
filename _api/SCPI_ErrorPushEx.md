---
title: SCPI_ErrorPushEx()
category: errors
order: 850
---

```c
void
SCPI_ErrorPushEx(
    scpi_t * context,
    int16_t err,
    char * info,
    size_t info_len);
```

Same as [`SCPI_ErrorPush()`]({{ site.baseurl }}/api/SCPI_ErrorPush) with additional device-dependent information `info`. The text is copied.

`info_len` is the length of the text. With `info_len` 0, `info` must be NUL terminated. `info` can be `NULL`.

The information is stored only with `USE_DEVICE_DEPENDENT_ERROR_INFORMATION=1`.

Usage example
---

```c
SCPI_ErrorPushEx(context, SCPI_ERROR_DATA_OUT_OF_RANGE, "max 10", 0);
/* SYSTem:ERRor? returns -222,"Data out of range;max 10" */
```
