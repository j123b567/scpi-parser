---
title: SCPI_ParamArrayDouble()
category: parameters_array
order: 180
---

```c
scpi_bool_t
SCPI_ParamArrayDouble(
    scpi_t * context,
    double * data,
    size_t i_count,
    size_t * o_count,
    scpi_array_format_t format,
    scpi_bool_t mandatory);
```

Read up to `i_count` parameters separated by comma to the array `data`. The number of values read is stored in `o_count`. Each value is read by [`SCPI_ParamDouble()`]({{ site.baseurl }}/api/SCPI_ParamDouble).

`format` must be `SCPI_FORMAT_ASCII`. For other formats, the function returns `FALSE` and does nothing.

With `mandatory` set to `TRUE`, at least one value is required. An empty optional list returns `TRUE` with `o_count` 0.

If the second or a later value is invalid, the error is reported, but the function still returns `TRUE` with the values before it. Check [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred).

Usage example
---

```c
double data[10];
size_t count;

if (!SCPI_ParamArrayDouble(context, data, 10, &count, SCPI_FORMAT_ASCII, TRUE)
        || SCPI_ParamErrorOccurred(context)) {
    return SCPI_RES_ERR;
}
```
