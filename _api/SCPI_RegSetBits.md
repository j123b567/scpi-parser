---
title: SCPI_RegSetBits()
category: regs
order: 940
---

```c
void
SCPI_RegSetBits(
    scpi_t * context,
    scpi_reg_name_t name,
    scpi_reg_val_t bits);
```

Set given `bits` of the register, other bits are kept. Dependent registers are updated as in [`SCPI_RegSet()`]({{ site.baseurl }}/api/SCPI_RegSet).

Usage example
---

```c
/* measurement started */
SCPI_RegSetBits(context, SCPI_REG_OPERC, 1 << 4);
```
