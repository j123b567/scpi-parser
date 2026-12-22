---
title: SCPI_ParamChoice()
category: parameters
order: 80
---

```c
scpi_bool_t
SCPI_ParamChoice(
    scpi_t * context,
    const scpi_choice_def_t * options,
    int32_t * value,
    scpi_bool_t mandatory);
```

Read character data and find it in the list `options`. The tag of the matching option is stored in `value`.

Names of options use the same short and long form as command patterns. Unknown name gives -224 "Illegal parameter value", other types -104 "Data type error".

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.

Usage example
---

```c
static const scpi_choice_def_t trigger_source[] = {
    {"BUS", 5},
    {"IMMediate", 6},
    {"EXTernal", 7},
    SCPI_CHOICE_LIST_END /* termination of option list */
};

static scpi_result_t TRIG_Source(scpi_t * context) {
    int32_t source;

    if (!SCPI_ParamChoice(context, trigger_source, &source, TRUE)) {
        return SCPI_RES_ERR;
    }
    /* IMM or IMMEDIATE sets source to 6 */
    return SCPI_RES_OK;
}
```
