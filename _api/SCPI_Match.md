---
title: SCPI_Match()
category: commands
order: 780
---

```c
scpi_bool_t
SCPI_Match(
    const char * pattern,
    const char * value,
    size_t len);
```

Return `TRUE` if the command header `value` of the length `len` matches `pattern`. It does not need any context. See [Command patterns]({{ site.baseurl }}/basic/commands).

Usage example
---

```c
SCPI_Match("MEASure:VOLTage[:DC]?", "meas:volt?", 10); /* TRUE */
```
