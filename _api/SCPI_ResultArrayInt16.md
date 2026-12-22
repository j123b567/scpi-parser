---
title: SCPI_ResultArrayInt16()
category: results_array
order: 560
---

```c
size_t
SCPI_ResultArrayInt16(
    scpi_t * context,
    const int16_t * array,
    size_t count,
    scpi_array_format_t format);
```

Write array of signed 16 bit integers. Returns number of bytes written.

`format` is one of

* `SCPI_FORMAT_ASCII` - values separated by comma, each written by [`SCPI_ResultInt16()`]({{ site.baseurl }}/api/SCPI_ResultInt16)
* `SCPI_FORMAT_NORMAL` (`SCPI_FORMAT_BIGENDIAN`) - arbitrary block, most significant byte first
* `SCPI_FORMAT_SWAPPED` (`SCPI_FORMAT_LITTLEENDIAN`) - arbitrary block, least significant byte first
