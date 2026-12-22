---
title: SCPI_ResultCharacters()
category: results
order: 480
---

```c
size_t
SCPI_ResultCharacters(
    scpi_t * context,
    const char * data,
    size_t len);
```

Write `len` raw characters without quotes. Returns number of bytes written.

The data must not contain a separator (`,` or `;`) or a line ending. Use [`SCPI_ResultText()`]({{ site.baseurl }}/api/SCPI_ResultText) or [`SCPI_ResultArbitraryBlock()`]({{ site.baseurl }}/api/SCPI_ResultArbitraryBlock) for general data.
