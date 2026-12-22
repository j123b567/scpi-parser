---
title: SCPI_ParamToChoice()
category: parameters_ex
order: 290
---

```c
scpi_bool_t
SCPI_ParamToChoice(
    scpi_t * context,
    scpi_parameter_t * parameter,
    const scpi_choice_def_t * options,
    int32_t * value);
```

Find character data read by [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) in the list `options` and store the tag of the matching option in `value`.

Unknown name gives -224 "Illegal parameter value", other types -104 "Data type error".

See [`SCPI_ParamChoice()`]({{ site.baseurl }}/api/SCPI_ParamChoice) for an example of the list.
