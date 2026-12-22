---
title: SCPI_ErrorPop()
category: errors
order: 860
---

```c
scpi_bool_t
SCPI_ErrorPop(
    scpi_t * context,
    scpi_error_t * error);
```

Remove the oldest error from the queue and store it in `error`. If the queue is empty, `error_code` is 0 and the function still returns `TRUE`. `FALSE` is returned only for `NULL` arguments.

Release the error by [`SCPI_ErrorFree()`]({{ site.baseurl }}/api/SCPI_ErrorFree).

Usage example
---

```c
scpi_error_t error;

SCPI_ErrorPop(context, &error);
SCPI_ResultError(context, &error);
SCPI_ErrorFree(context, &error);
```
