---
title: SCPI_ErrorFree()
category: errors
order: 870
---

```c
void
SCPI_ErrorFree(
    scpi_t * context,
    scpi_error_t * error);
```

Free device-dependent information of an error returned by [`SCPI_ErrorPop()`]({{ site.baseurl }}/api/SCPI_ErrorPop). Call it before the error queue is used again. With [`SCPI_InitHeap()`]({{ site.baseurl }}/api/SCPI_InitHeap), errors must be freed in the order they were popped.

It does nothing with `USE_DEVICE_DEPENDENT_ERROR_INFORMATION=0`.
