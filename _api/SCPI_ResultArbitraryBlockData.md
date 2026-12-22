---
title: SCPI_ResultArbitraryBlockData()
category: results
order: 530
---

```c
size_t
SCPI_ResultArbitraryBlockData(
    scpi_t * context,
    const void * data,
    size_t len);
```

Write part of data of an arbitrary block started by [`SCPI_ResultArbitraryBlockHeader()`]({{ site.baseurl }}/api/SCPI_ResultArbitraryBlockHeader). Returns number of bytes written.

More data than announced in the header are not written and -310 "System error" is reported.
