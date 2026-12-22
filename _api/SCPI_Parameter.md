---
title: SCPI_Parameter()
category: parameters_ex
order: 190
---

```c
scpi_bool_t
SCPI_Parameter(
    scpi_t * context,
    scpi_parameter_t * parameter,
    scpi_bool_t mandatory);
```

Read next parameter without any conversion. All `SCPI_ParamXYZ()` functions are based on it. Use it for parameters that can have more types.

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.

Fields of `scpi_parameter_t`
---

* `type` - type of the parameter, one of
  * `SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA` - `10.5`
  * `SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX` - `10.5 V`
  * `SCPI_TOKEN_HEXNUM`, `SCPI_TOKEN_OCTNUM`, `SCPI_TOKEN_BINNUM` - `#HFF`, without the prefix `#H`
  * `SCPI_TOKEN_PROGRAM_MNEMONIC` - `MINimum`
  * `SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA`, `SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA` - `"text"`, with quotes
  * `SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA` - `#12AB`, only the data `AB`
  * `SCPI_TOKEN_PROGRAM_EXPRESSION` - `(1,2:5)`, with parentheses
* `ptr` - pointer to the input buffer, not NUL terminated, valid only in the command callback
* `len` - length of the parameter

Convert the parameter by [`SCPI_ParamToInt32()`]({{ site.baseurl }}/api/SCPI_ParamToInt32), [`SCPI_ParamToUInt32()`]({{ site.baseurl }}/api/SCPI_ParamToUInt32), [`SCPI_ParamToInt64()`]({{ site.baseurl }}/api/SCPI_ParamToInt64), [`SCPI_ParamToUInt64()`]({{ site.baseurl }}/api/SCPI_ParamToUInt64), [`SCPI_ParamToFloat()`]({{ site.baseurl }}/api/SCPI_ParamToFloat), [`SCPI_ParamToDouble()`]({{ site.baseurl }}/api/SCPI_ParamToDouble), [`SCPI_ParamToChoice()`]({{ site.baseurl }}/api/SCPI_ParamToChoice), or read a list by [`SCPI_ExprNumericListEntry()`]({{ site.baseurl }}/api/SCPI_ExprNumericListEntry) and [`SCPI_ExprChannelListEntry()`]({{ site.baseurl }}/api/SCPI_ExprChannelListEntry).

Usage example
---

```c
/* accepts integer or AUTO */
scpi_parameter_t param;
int32_t value;

if (!SCPI_Parameter(context, &param, TRUE)) {
    return SCPI_RES_ERR;
}
if (SCPI_ParamIsNumber(&param, FALSE)) {
    if (!SCPI_ParamToInt32(context, &param, &value)) {
        return SCPI_RES_ERR;
    }
} else if (!SCPI_ParamToChoice(context, &param, auto_options, &value)) {
    return SCPI_RES_ERR;
}
```
