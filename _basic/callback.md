---
title: Command callback
order: 20
---

```c
static scpi_result_t DMM_ConfigureVoltageDc(scpi_t * context) {
    double range;
    double resolution;

    /* mandatory parameter */
    if (!SCPI_ParamDouble(context, &range, TRUE)) {
        return SCPI_RES_ERR;
    }

    /* optional parameter */
    if (!SCPI_ParamDouble(context, &resolution, FALSE)) {
        if (SCPI_ParamErrorOccurred(context)) {
            return SCPI_RES_ERR; /* invalid parameter */
        }
        resolution = 0.001; /* missing parameter, use default */
    }

    configure(range, resolution);
    return SCPI_RES_OK;
}
```

Return `SCPI_RES_OK` on success and `SCPI_RES_ERR` on failure. If no error was reported before `SCPI_RES_ERR` is returned, -200 "Execution error" is reported. Use [`SCPI_ErrorPush()`]({{ site.baseurl }}/api/SCPI_ErrorPush) to report your own error.

Reading parameters
---

Each function reads the next parameter. It is not possible to return to a previous one. If some parameters are not read by the callback, -108 "Parameter not allowed" is reported after it returns.

If the argument `mandatory` is `TRUE`, a missing parameter is reported as -109 "Missing parameter".

| Parameter | Function |
|-----------|----------|
| Integer | [`SCPI_ParamInt32()`]({{ site.baseurl }}/api/SCPI_ParamInt32), [`SCPI_ParamUInt32()`]({{ site.baseurl }}/api/SCPI_ParamUInt32), [`SCPI_ParamInt64()`]({{ site.baseurl }}/api/SCPI_ParamInt64), [`SCPI_ParamUInt64()`]({{ site.baseurl }}/api/SCPI_ParamUInt64) |
| Floating point number | [`SCPI_ParamFloat()`]({{ site.baseurl }}/api/SCPI_ParamFloat), [`SCPI_ParamDouble()`]({{ site.baseurl }}/api/SCPI_ParamDouble) |
| Number with unit or special value (`DEF`, `MIN`, ...) | [`SCPI_ParamNumber()`]({{ site.baseurl }}/api/SCPI_ParamNumber) |
| Boolean | [`SCPI_ParamBool()`]({{ site.baseurl }}/api/SCPI_ParamBool) |
| Value from a list | [`SCPI_ParamChoice()`]({{ site.baseurl }}/api/SCPI_ParamChoice) |
| String | [`SCPI_ParamCopyText()`]({{ site.baseurl }}/api/SCPI_ParamCopyText) |
| Arbitrary block | [`SCPI_ParamArbitraryBlock()`]({{ site.baseurl }}/api/SCPI_ParamArbitraryBlock) |
| Raw characters of any parameter | [`SCPI_ParamCharacters()`]({{ site.baseurl }}/api/SCPI_ParamCharacters) |
| Array of numbers | [`SCPI_ParamArrayInt32()`]({{ site.baseurl }}/api/SCPI_ParamArrayInt32), [`SCPI_ParamArrayDouble()`]({{ site.baseurl }}/api/SCPI_ParamArrayDouble), ... |
| Numeric list, channel list | [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) with [`SCPI_ExprNumericListEntryInt()`]({{ site.baseurl }}/api/SCPI_ExprNumericListEntryInt) or [`SCPI_ExprChannelListEntry()`]({{ site.baseurl }}/api/SCPI_ExprChannelListEntry) |
| Parameter with more possible types | [`SCPI_Parameter()`]({{ site.baseurl }}/api/SCPI_Parameter) |

Pointers returned by `SCPI_Parameter`, `SCPI_ParamCharacters` and `SCPI_ParamArbitraryBlock` point to the input buffer and are valid only in the callback.

Writing results
---

Separators between results and the end of the response are written automatically. A query can call the functions more times to return more values.

```c
static scpi_result_t DMM_StateQ(scpi_t * context) {
    SCPI_ResultInt32(context, 10);
    SCPI_ResultText(context, "abc");
    SCPI_ResultBool(context, TRUE);
    return SCPI_RES_OK; /* 10,"abc",1 */
}
```

| Result | Function |
|--------|----------|
| Integer | [`SCPI_ResultInt32()`]({{ site.baseurl }}/api/SCPI_ResultInt32), [`SCPI_ResultUInt32()`]({{ site.baseurl }}/api/SCPI_ResultUInt32) and variants for 8, 16 and 64 bits |
| Integer in base 2, 8 or 16 | [`SCPI_ResultUInt32Base()`]({{ site.baseurl }}/api/SCPI_ResultUInt32Base) and variants for 8, 16 and 64 bits |
| Floating point number | [`SCPI_ResultFloat()`]({{ site.baseurl }}/api/SCPI_ResultFloat), [`SCPI_ResultDouble()`]({{ site.baseurl }}/api/SCPI_ResultDouble) |
| Number with unit | [`SCPI_NumberToStr()`]({{ site.baseurl }}/api/SCPI_NumberToStr) and [`SCPI_ResultMnemonic()`]({{ site.baseurl }}/api/SCPI_ResultMnemonic) |
| Boolean | [`SCPI_ResultBool()`]({{ site.baseurl }}/api/SCPI_ResultBool) |
| Value from a list | [`SCPI_ResultChoice()`]({{ site.baseurl }}/api/SCPI_ResultChoice) |
| String | [`SCPI_ResultText()`]({{ site.baseurl }}/api/SCPI_ResultText) |
| Text without quotes | [`SCPI_ResultMnemonic()`]({{ site.baseurl }}/api/SCPI_ResultMnemonic), [`SCPI_ResultCharacters()`]({{ site.baseurl }}/api/SCPI_ResultCharacters) |
| Arbitrary block | [`SCPI_ResultArbitraryBlock()`]({{ site.baseurl }}/api/SCPI_ResultArbitraryBlock) |
| Array | [`SCPI_ResultArrayInt32()`]({{ site.baseurl }}/api/SCPI_ResultArrayInt32), [`SCPI_ResultArrayDouble()`]({{ site.baseurl }}/api/SCPI_ResultArrayDouble), ... |

One callback for more commands
---

Use [`SCPI_CmdTag()`]({{ site.baseurl }}/api/SCPI_CmdTag) or [`SCPI_IsCmd()`]({{ site.baseurl }}/api/SCPI_IsCmd) to detect the current command and [`SCPI_CommandNumbers()`]({{ site.baseurl }}/api/SCPI_CommandNumbers) to read numeric suffixes like in `OUTPut3`.
