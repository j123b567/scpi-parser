---
title: SCPI_Input()
category: parser
order: 810
---

```c
scpi_bool_t
SCPI_Input(
    scpi_t * context,
    const char * data,
    int len);
```

Process `len` bytes of received data. Data can be split at any position. Each command is executed as soon as its terminator (`;` or LF) arrives.

Call it with `len` 0 to signal the end of message (END), e.g. for a message without LF or after a timeout. The rest of the input is then executed.

Returns `FALSE` if any command failed or some data were discarded. All errors are also in the error queue.

The input buffer must hold the header path and one command with its parameters. Longer input gives -363 "Input buffer overrun" and the rest of the message is discarded.

See [Input processing]({{ site.baseurl }}/basic/input), [`SCPI_InputClear()`]({{ site.baseurl }}/api/SCPI_InputClear) and [`SCPI_Parse()`]({{ site.baseurl }}/api/SCPI_Parse).
