---
title: SCPI_ResultArrayUInt8()
category: results_array
order: 550
---

```c
size_t
SCPI_ResultArrayUInt8(
    scpi_t * context,
    const uint8_t * array,
    size_t count,
    scpi_array_format_t format);
```

Write array of unsigned 8 bit integers. Returns number of bytes written.

`format` is one of

* `SCPI_FORMAT_ASCII` - values separated by comma, each written by [`SCPI_ResultUInt8()`]({{ site.baseurl }}/api/SCPI_ResultUInt8)
* `SCPI_FORMAT_NORMAL` (`SCPI_FORMAT_BIGENDIAN`) - arbitrary block, most significant byte first
* `SCPI_FORMAT_SWAPPED` (`SCPI_FORMAT_LITTLEENDIAN`) - arbitrary block, least significant byte first
