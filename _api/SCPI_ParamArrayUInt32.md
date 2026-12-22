---
title: SCPI_ParamArrayUInt32()
category: parameters_array
order: 140
---

```c
scpi_bool_t
SCPI_ParamArrayUInt32(
    scpi_t * context,
    uint32_t * data,
    size_t i_count,
    size_t * o_count,
    scpi_array_format_t format,
    scpi_bool_t mandatory);
```

Read up to `i_count` parameters separated by comma to the array `data`. The number of values read is stored in `o_count`. Each value is read by [`SCPI_ParamUInt32()`]({{ site.baseurl }}/api/SCPI_ParamUInt32).

`format` must be `SCPI_FORMAT_ASCII`. For other formats, the function returns `FALSE` and does nothing.

With `mandatory` set to `TRUE`, at least one value is required. An empty optional list returns `TRUE` with `o_count` 0.

If the second or a later value is invalid, the error is reported, but the function still returns `TRUE` with the values before it. Check [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred).

Usage example
---

```c
uint32_t data[10];
size_t count;

if (!SCPI_ParamArrayUInt32(context, data, 10, &count, SCPI_FORMAT_ASCII, TRUE)
        || SCPI_ParamErrorOccurred(context)) {
    return SCPI_RES_ERR;
}
```
