---
title: SCPI_ChoiceToName()
category: parameters_ex
order: 300
---

```c
scpi_bool_t
SCPI_ChoiceToName(
    const scpi_choice_def_t * options,
    int32_t tag,
    const char ** text);
```

Find the first option with the given `tag` and store its name in `text`. The name is the pattern from the list, e.g. `IMMediate`. Return `FALSE` if the tag is not found.

Use [`SCPI_ResultChoice()`]({{ site.baseurl }}/api/SCPI_ResultChoice) to write the name as a response.

Usage example
---

```c
const char * name;

if (SCPI_ChoiceToName(trigger_source, 6, &name)) {
    printf("%s\n", name); /* IMMediate */
}
```
