---
title: SCPI_InputClear()
category: parser
order: 820
---

```c
void
SCPI_InputClear(
    scpi_t * context);
```

Discard received input that is not executed yet. Call it when a client disconnects or on Device Clear, otherwise an incomplete command would be joined with the next input.

A response to commands already executed is terminated. The error queue is kept.
