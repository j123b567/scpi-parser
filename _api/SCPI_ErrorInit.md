---
title: SCPI_ErrorInit()
category: errors
order: 910
---

```c
void
SCPI_ErrorInit(
    scpi_t * context,
    scpi_error_t * data,
    int16_t size);
```

Initialize the error queue. It is called by [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init), there is usually no need to use it.
