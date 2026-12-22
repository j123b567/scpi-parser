---
title: SCPI_IsCmd()
category: commands
order: 770
---

```c
scpi_bool_t
SCPI_IsCmd(
    scpi_t * context,
    const char * cmd);
```

Return `TRUE` if `cmd` matches the pattern of the current command. It allows one callback to handle more commands. [`SCPI_CmdTag()`]({{ site.baseurl }}/api/SCPI_CmdTag) is faster.

Usage example
---

```c
if (SCPI_IsCmd(context, "MEASure:VOLTage:DC?")) {
    /* ... */
}
```
