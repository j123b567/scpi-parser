---
title: SCPI_NumberToStr()
category: results_helper
order: 700
---

```c
size_t
SCPI_NumberToStr(
    scpi_t * context,
    const scpi_choice_def_t * special,
    scpi_number_t * value,
    char * str,
    size_t len);
```

Convert number to string including its unit, e.g. `1500 V`. `len` is the size of `str`. Returns number of characters written without the terminating NUL. The result is always NUL terminated, but it can be cut.

Special values are converted to their name from the list `special`, e.g. `MINimum`. `SCPI_NUM_INF`, `SCPI_NUM_NINF` and `SCPI_NUM_NAN` are converted to `9.9E+37`, `-9.9E+37` and `9.91E+37`.

It is the counterpart of [`SCPI_ParamNumber()`]({{ site.baseurl }}/api/SCPI_ParamNumber).

Usage example
---

```c
char text[32];

SCPI_NumberToStr(context, scpi_special_numbers_def, &number, text, sizeof (text));
SCPI_ResultMnemonic(context, text);
```
