---
title: SCPI_ResultArrayDouble()
category: results_array
order: 630
---

```c
size_t
SCPI_ResultArrayDouble(
    scpi_t * context,
    const double * array,
    size_t count,
    scpi_array_format_t format);
```

Write array of 64 bit floating point numbers. Returns number of bytes written.

`format` is one of

* `SCPI_FORMAT_ASCII` - values separated by comma, each written by [`SCPI_ResultDouble()`]({{ site.baseurl }}/api/SCPI_ResultDouble)
* `SCPI_FORMAT_NORMAL` (`SCPI_FORMAT_BIGENDIAN`) - arbitrary block, most significant byte first
* `SCPI_FORMAT_SWAPPED` (`SCPI_FORMAT_LITTLEENDIAN`) - arbitrary block, least significant byte first
