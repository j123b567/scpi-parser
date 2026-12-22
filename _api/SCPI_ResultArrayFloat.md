---
title: SCPI_ResultArrayFloat()
category: results_array
order: 620
---

```c
size_t
SCPI_ResultArrayFloat(
    scpi_t * context,
    const float * array,
    size_t count,
    scpi_array_format_t format);
```

Write array of 32 bit floating point numbers. Returns number of bytes written.

`format` is one of

* `SCPI_FORMAT_ASCII` - values separated by comma, each written by [`SCPI_ResultFloat()`]({{ site.baseurl }}/api/SCPI_ResultFloat)
* `SCPI_FORMAT_NORMAL` (`SCPI_FORMAT_BIGENDIAN`) - arbitrary block, most significant byte first
* `SCPI_FORMAT_SWAPPED` (`SCPI_FORMAT_LITTLEENDIAN`) - arbitrary block, least significant byte first
