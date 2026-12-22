---
title: SCPI_ResultChoice()
category: results
order: 490
---

```c
size_t
SCPI_ResultChoice(
    scpi_t * context,
    const scpi_choice_def_t * options,
    int32_t tag);
```

Write short form of the option with the given `tag`, e.g. `IMM` for `IMMediate`. Returns number of bytes written, 0 if the tag is not found.

It is the counterpart of [`SCPI_ParamChoice()`]({{ site.baseurl }}/api/SCPI_ParamChoice).
