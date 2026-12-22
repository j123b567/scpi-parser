---
title: SCPI_ResultArrayUInt64()
category: results_array
order: 610
---

```c
size_t
SCPI_ResultArrayUInt64(
    scpi_t * context,
    const uint64_t * array,
    size_t count,
    scpi_array_format_t format);
```

Write array of unsigned 64 bit integers. Returns number of bytes written.

`format` is one of

* `SCPI_FORMAT_ASCII` - values separated by comma, each written by [`SCPI_ResultUInt64()`]({{ site.baseurl }}/api/SCPI_ResultUInt64)
* `SCPI_FORMAT_NORMAL` (`SCPI_FORMAT_BIGENDIAN`) - arbitrary block, most significant byte first
* `SCPI_FORMAT_SWAPPED` (`SCPI_FORMAT_LITTLEENDIAN`) - arbitrary block, least significant byte first
