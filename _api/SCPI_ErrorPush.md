---
title: SCPI_ErrorPush()
category: errors
order: 840
---

```c
void
SCPI_ErrorPush(
    scpi_t * context,
    int16_t err);
```

Add error to the error queue. It also sets the related bit of the Standard Event Status Register and calls the `error` callback of the interface.

If the queue is full, the last error is replaced by -350 "Queue overflow".

See [Errors]({{ site.baseurl }}/basic/errors) for the list of errors.
