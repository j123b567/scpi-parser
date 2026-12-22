---
title: SCPI_ParamArbitraryBlock()
category: parameters
order: 120
---

```c
scpi_bool_t
SCPI_ParamArbitraryBlock(
    scpi_t * context,
    const char ** value,
    size_t * len,
    scpi_bool_t mandatory);
```

Read arbitrary block, e.g. `#12AB` returns `AB` with `len` 2.

`value` points to the input buffer. It is not NUL terminated and it is valid only in the command callback. The whole block must fit into the input buffer.

Other data types give -104 "Data type error". Blocks of indefinite length (`#0`) are not supported.

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.
