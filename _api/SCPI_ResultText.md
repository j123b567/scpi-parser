---
title: SCPI_ResultText()
category: results
order: 460
---

```c
size_t
SCPI_ResultText(
    scpi_t * context,
    const char * data);
```

Write string in double quotes. Quotes inside are doubled: `a"b` is written as `"a""b"`. Returns number of bytes written.

`data` must be NUL terminated.
