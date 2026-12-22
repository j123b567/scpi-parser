---
title: SCPI_ParamCharacters()
category: parameters
order: 110
---

```c
scpi_bool_t
SCPI_ParamCharacters(
    scpi_t * context,
    const char ** value,
    size_t * len,
    scpi_bool_t mandatory);
```

Read parameter of any type as raw characters.

`value` points to the input buffer. It is not NUL terminated and it is valid only in the command callback.

Outer quotes of a string are removed, but doubled quotes inside are kept. Use [`SCPI_ParamCopyText()`]({{ site.baseurl }}/api/SCPI_ParamCopyText) to convert them. For an arbitrary block, only its data are returned.

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.
