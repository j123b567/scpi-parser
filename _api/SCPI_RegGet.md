---
title: SCPI_RegGet()
category: regs
order: 920
---

```c
scpi_reg_val_t
SCPI_RegGet(
    scpi_t * context,
    scpi_reg_name_t name);
```

Return value of the register. See [Status registers]({{ site.baseurl }}/basic/registers) for the list of registers.
