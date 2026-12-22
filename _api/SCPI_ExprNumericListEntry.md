---
title: SCPI_ExprNumericListEntry()
category: expressions
order: 730
---

```c
scpi_expr_result_t
SCPI_ExprNumericListEntry(
    scpi_t * context,
    scpi_parameter_t * param,
    int index,
    scpi_bool_t * isRange,
    scpi_parameter_t * valueFrom,
    scpi_parameter_t * valueTo);
```

Read one entry of a numeric list, e.g. `(1,2:50,80)`, as unconverted parameters. Convert them by `SCPI_ParamToXYZ()` functions. [`SCPI_ExprNumericListEntryInt()`]({{ site.baseurl }}/api/SCPI_ExprNumericListEntryInt) and [`SCPI_ExprNumericListEntryDouble()`]({{ site.baseurl }}/api/SCPI_ExprNumericListEntryDouble) do it in one step.

`param` is the expression read by [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter), `index` is the position in the list, starting from 0.

Returns

* `SCPI_EXPR_OK` - the entry was read. If `isRange` is `TRUE`, the entry is a range `from:to`, otherwise only "from" is valid
* `SCPI_EXPR_NO_MORE` - there is no entry at this index
* `SCPI_EXPR_ERROR` - error in the expression, already reported

The whole expression is checked on every call, so an invalid list gives an error for every index.
