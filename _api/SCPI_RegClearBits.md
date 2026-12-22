---
title: SCPI_RegClearBits()
category: regs
order: 950
---

```c
void
SCPI_RegClearBits(
    scpi_t * context,
    scpi_reg_name_t name,
    scpi_reg_val_t bits);
```

Clear given `bits` of the register, other bits are kept. Dependent registers are updated as in [`SCPI_RegSet()`]({{ site.baseurl }}/api/SCPI_RegSet).
