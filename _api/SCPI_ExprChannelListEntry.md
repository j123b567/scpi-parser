---
title: SCPI_ExprChannelListEntry()
category: expressions
order: 740
---

```c
scpi_expr_result_t
SCPI_ExprChannelListEntry(
    scpi_t * context,
    scpi_parameter_t * param,
    int index,
    scpi_bool_t * isRange,
    int32_t * valuesFrom,
    int32_t * valuesTo,
    size_t length,
    size_t * dimensions);
```

Read one entry of a channel list, e.g. `(@1!2:3!4,5!6)`.

`param` is the expression read by [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter), `index` is the position in the list, starting from 0.

Returns

* `SCPI_EXPR_OK` - the entry was read. If `isRange` is `TRUE`, the entry is a range `from:to`, otherwise only "from" is valid
* `SCPI_EXPR_NO_MORE` - there is no entry at this index
* `SCPI_EXPR_ERROR` - error in the expression, already reported

The whole expression is checked on every call, so an invalid list gives an error for every index.

`dimensions` is the real number of dimensions of the entry, e.g. 2 for `1!2`. Both ends of a range have the same number of dimensions.

`length` is the size of the arrays `valuesFrom` and `valuesTo`. Dimensions beyond it are not stored, so check that `dimensions` is not greater than `length`. The arrays can be `NULL` if `length` is 0, e.g. to get only `dimensions`.

Module channel lists and channel names are not supported.

Usage example
---

```c
#define MAX_DIMENSIONS 2

static scpi_result_t ROUT_Close(scpi_t * context) {
    scpi_parameter_t list;
    scpi_expr_result_t res;
    scpi_bool_t is_range;
    int32_t from[MAX_DIMENSIONS];
    int32_t to[MAX_DIMENSIONS];
    size_t dimensions;
    int i;

    if (!SCPI_Parameter(context, &list, TRUE)) {
        return SCPI_RES_ERR;
    }

    for (i = 0; (res = SCPI_ExprChannelListEntry(context, &list, i, &is_range,
            from, to, MAX_DIMENSIONS, &dimensions)) == SCPI_EXPR_OK; i++) {
        if (dimensions != 2) {
            SCPI_ErrorPush(context, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
            return SCPI_RES_ERR;
        }
        if (is_range) {
            closeRange(from[0], from[1], to[0], to[1]);
        } else {
            closeChannel(from[0], from[1]);
        }
    }

    return (res == SCPI_EXPR_ERROR) ? SCPI_RES_ERR : SCPI_RES_OK;
}
```

Expansion of ranges to single channels is in `TEST_Chanlst` in [`scpi-def.c`](https://github.com/j123b567/scpi-parser/blob/master/examples/common/scpi-def.c).
