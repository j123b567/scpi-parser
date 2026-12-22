---
title: SCPI_CommandNumbers()
category: commands
order: 750
---

```c
scpi_bool_t
SCPI_CommandNumbers(
    scpi_t * context,
    int32_t * numbers,
    size_t len,
    int32_t default_value);
```

Get numeric suffixes of the current command, e.g. 3 for `OUTPut3:FREQuency` and the pattern `OUTPut#:FREQuency`.

`numbers` is an array filled with one number for each `#` in the pattern, `len` is its size. A keyword without a number and an omitted optional keyword give `default_value`. Use 1 for the SCPI default, or e.g. -1 to detect that the number was not entered.

The range of numbers must be checked by the callback. Report -114 `SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE` if it is wrong. Numbers that do not fit into `int32_t` are rejected by the library.

Returns `FALSE` if there is no current command.

Usage example
---

```c
/* {.pattern = "TEST#:NUMbers#", .callback = TEST_Numbers} */
static scpi_result_t TEST_Numbers(scpi_t * context) {
    int32_t numbers[2];

    SCPI_CommandNumbers(context, numbers, 2, 1);
    /* TEST2:NUM3 gives 2, 3
     * TEST:NUM3  gives 1, 3
     * TEST:NUM   gives 1, 1 */
    return SCPI_RES_OK;
}
```
