---
title: SCPI_Parse()
category: parser
order: 830
---

```c
scpi_bool_t
SCPI_Parse(
    scpi_t * context,
    char * data,
    int len);
```

Execute complete message in `data` without using the input buffer. Use it if the application has its own buffer with the whole message. The end of data is the end of the message, LF is not needed. More messages separated by LF are also accepted.

`data` must be writable, because the parser modifies it, and must be NUL terminated. `len` is the length without the NUL.

Returns `FALSE` if any command failed.

See also [`SCPI_Input()`]({{ site.baseurl }}/api/SCPI_Input).
