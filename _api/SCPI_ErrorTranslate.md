---
title: SCPI_ErrorTranslate()
category: errors
order: 900
---

```c
const char *
SCPI_ErrorTranslate(
    int16_t err);
```

Return description of the error, e.g. "Undefined header" for -113, or "Unknown error". With `USE_FULL_ERROR_LIST=0`, only errors of the minimal list are known.
