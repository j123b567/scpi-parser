---
title: SCPI_RegSet()
category: regs
order: 930
---

```c
void
SCPI_RegSet(
    scpi_t * context,
    scpi_reg_name_t name,
    scpi_reg_val_t val);
```

Set value of the register. Dependent registers are updated: a condition register updates its event register, event and enable registers update the summary bit, and a service request is generated if needed.

See [Status registers]({{ site.baseurl }}/basic/registers) for the list of registers.
