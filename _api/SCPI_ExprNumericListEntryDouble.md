---
title: SCPI_ExprNumericListEntryDouble()
category: expressions
order: 720
---

```c
scpi_expr_result_t
SCPI_ExprNumericListEntryDouble(
    scpi_t * context,
    scpi_parameter_t * param,
    int index,
    scpi_bool_t * isRange,
    double * valueFrom,
    double * valueTo);
```

Read one entry of a numeric list, e.g. `(1.5,2:50,80)`, as floating point numbers.

`param` is the expression read by [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter), `index` is the position in the list, starting from 0.

Returns

* `SCPI_EXPR_OK` - the entry was read. If `isRange` is `TRUE`, the entry is a range `from:to`, otherwise only "from" is valid
* `SCPI_EXPR_NO_MORE` - there is no entry at this index
* `SCPI_EXPR_ERROR` - error in the expression, already reported

The whole expression is checked on every call, so an invalid list gives an error for every index.

Usage example
---

```c
scpi_parameter_t list;
scpi_expr_result_t res;
scpi_bool_t is_range;
double from, to;
int i;

if (!SCPI_Parameter(context, &list, TRUE)) {
    return SCPI_RES_ERR;
}
for (i = 0; (res = SCPI_ExprNumericListEntryDouble(context, &list, i, &is_range, &from, &to)) == SCPI_EXPR_OK; i++) {
    if (is_range) {
        /* from:to */
    } else {
        /* from */
    }
}
if (res == SCPI_EXPR_ERROR) {
    return SCPI_RES_ERR;
}
```
