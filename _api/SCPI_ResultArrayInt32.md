---
title: SCPI_ResultArrayInt32()
category: results_array
order: 580
---

```c
size_t
SCPI_ResultArrayInt32(
    scpi_t * context,
    const int32_t * array,
    size_t count,
    scpi_array_format_t format);
```

Write array of signed 32 bit integers. Returns number of bytes written.

`format` is one of

* `SCPI_FORMAT_ASCII` - values separated by comma, each written by [`SCPI_ResultInt32()`]({{ site.baseurl }}/api/SCPI_ResultInt32)
* `SCPI_FORMAT_NORMAL` (`SCPI_FORMAT_BIGENDIAN`) - arbitrary block, most significant byte first
* `SCPI_FORMAT_SWAPPED` (`SCPI_FORMAT_LITTLEENDIAN`) - arbitrary block, least significant byte first
