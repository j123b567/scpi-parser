---
title: SCPI_ParamCopyText()
category: parameters
order: 100
---

```c
scpi_bool_t
SCPI_ParamCopyText(
    scpi_t * context,
    char * buffer,
    size_t buffer_len,
    size_t * copy_len,
    scpi_bool_t mandatory);
```

Read string parameter (`"text"` or `'text'`) to `buffer`. Outer quotes are removed and doubled quotes are converted to single ones: `"a ""b"" c"` is copied as `a "b" c`.

`copy_len` is the number of copied characters. The terminating NUL is written only if there is room for it, so reserve one byte as in the example.

Text longer than `buffer_len` gives -223 "Too much data", other data types -104 "Data type error".

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.

Usage example
---

```c
static scpi_result_t DISP_Text(scpi_t * context) {
    char text[33];
    size_t len;

    if (!SCPI_ParamCopyText(context, text, sizeof (text) - 1, &len, TRUE)) {
        return SCPI_RES_ERR;
    }
    text[len] = '\0';
    displayText(text);
    return SCPI_RES_OK;
}
```
