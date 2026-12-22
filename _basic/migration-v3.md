---
title: Migration from v2 to v3
order: 90
---

Version 3 follows IEEE 488.2 and SCPI-99 more strictly. Existing command tables and callbacks work, but check these changes.

Required steps
---

1. Rebuild the application with the new headers. The layout of `scpi_t` changed and the shared library is now `libscpi.so.3`.
2. If you have your own list of source files, replace `lexer.c` by `scanner.c`.
3. Compile the library and the application with the same [configuration]({{ site.baseurl }}/basic/config).
4. If your clients expect CR LF, set `SCPI_LINE_ENDING=LINE_ENDING_CRLF`. The default is now LF.
5. If your clients send only CR, change them to LF or CR LF. A lone CR no longer ends a message.
6. Do not keep pointers from `SCPI_Parameter`, `SCPI_ParamCharacters` and `SCPI_ParamArbitraryBlock` after the callback returns.
7. Call [`SCPI_InputClear()`]({{ site.baseurl }}/api/SCPI_InputClear) when a client disconnects.
8. If you call [`SCPI_ErrorPop()`]({{ site.baseurl }}/api/SCPI_ErrorPop), release the error by [`SCPI_ErrorFree()`]({{ site.baseurl }}/api/SCPI_ErrorFree) instead of `free`.

Input
---

| v2 | v3 |
|----|----|
| Commands are executed after the whole message is received | Each command is executed as soon as its `;` or LF arrives |
| The input buffer holds the whole message | The input buffer holds one command with its header path |
| `SCPI_Input` returns the result of the last message | `SCPI_Input` returns `FALSE` if any command failed |
| Syntax errors give -101 | Syntax errors have specific codes, e.g. -102, -103 or -121 |
| Empty commands (`A;;B`, `A;`) are ignored | They give -102 "Syntax error", other commands are executed |
| Error of a trailing comma (`A 1,`) depends on the callback | It gives -102 and the command is not executed |
| `A:B 1;*CLS;C 2` executes `C` | It executes `A:C`, a common command keeps the header path |

Command patterns
---

* Optional part with more keywords must be complete: `A[:B:C]` does not match `A:B`. Use `A[:B[:C]]` to accept it.
* Repeated keywords work, e.g. `A[:B]:B` matches also `A:B`. The first matching entry of the table is used, so check the order of similar patterns.
* Patterns with unbalanced brackets do not match.

Parameters
---

| Input | v2 | v3 |
|-------|----|----|
| `2.6` as integer | 2 | 3 |
| `1e1` as integer | 1 | 10 |
| `3000000000` as `int32_t` | wrapped value | -222 "Data out of range" |
| `1e40` as double | 1e40 | -222 "Data out of range" |
| string in `SCPI_ParamNumber` | `FALSE` without error | -104 "Data type error" |
| `(1,2,)` as numeric list | valid entries 1 and 2 | -170 "Expression error" for every entry |

Output values are not changed if reading of a number fails.

Responses
---

| Value | v2 | v3 |
|-------|----|----|
| End of response | CR LF | LF |
| Infinity, negative infinity, NaN | `inf`, `-inf`, `nan` | `9.9E+37`, `-9.9E+37`, `9.91E+37` |
| Exponent | `1e-09` | `1E-09` |
| `A?;B?` with failed `B?` | `10;` | `10` |

Status registers
---

* `STB`, `SRE`, `ESR` and `ESE` have 8 bits, bit 15 of other registers is always 0.
* Values of `*ESE` and `*SRE` over 255 give -222.
* A service request is generated only when a new enabled bit is set.
* Writing an enable register updates the summary bit.
* Positive error numbers set `ESR_DER`.
* `STATus:PRESet` clears enable registers of OPERation and QUEStionable and keeps their event registers.

Removed macros
---

`HAVE_STRTOF`, `HAVE_STRTOLL`, `SCPIDEFINE_strtof`, `SCPIDEFINE_strtoll` and `SCPIDEFINE_strtoull`.

What is new
---

* [`SCPI_InputClear()`]({{ site.baseurl }}/api/SCPI_InputClear), [`SCPI_ResultChoice()`]({{ site.baseurl }}/api/SCPI_ResultChoice) and [`SCPI_ErrorFree()`]({{ site.baseurl }}/api/SCPI_ErrorFree)
* [Subtables and check of number of parameters]({{ site.baseurl }}/basic/commands)

Upgrade from v2.1 or older
---

These changes were made in v2.2:

* The context is initialized by arguments of [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init), not by filling `scpi_t`.
* [`SCPI_ErrorPop()`]({{ site.baseurl }}/api/SCPI_ErrorPop) stores the error to `scpi_error_t`.
* [`SCPI_CommandNumbers()`]({{ site.baseurl }}/api/SCPI_CommandNumbers) has a new argument `default_value`.
* `value` and `tag` of `scpi_number_t` are now `content.value` and `content.tag`.
* Integer functions were renamed:

| Old name | New name |
|----------|----------|
| `SCPI_ParamInt` | [`SCPI_ParamInt32()`]({{ site.baseurl }}/api/SCPI_ParamInt32) |
| `SCPI_ParamUnsignedInt` | [`SCPI_ParamUInt32()`]({{ site.baseurl }}/api/SCPI_ParamUInt32) |
| `SCPI_ParamToInt` | [`SCPI_ParamToInt32()`]({{ site.baseurl }}/api/SCPI_ParamToInt32) |
| `SCPI_ParamToUnsignedInt` | [`SCPI_ParamToUInt32()`]({{ site.baseurl }}/api/SCPI_ParamToUInt32) |
| `SCPI_ResultInt` | [`SCPI_ResultInt32()`]({{ site.baseurl }}/api/SCPI_ResultInt32) |
| `SCPI_ResultIntBase` | [`SCPI_ResultUInt32Base()`]({{ site.baseurl }}/api/SCPI_ResultUInt32Base) |
| `SCPI_LongToStr` | [`SCPI_Int32ToStr()`]({{ site.baseurl }}/api/SCPI_Int32ToStr), [`SCPI_UInt32ToStrBase()`]({{ site.baseurl }}/api/SCPI_UInt32ToStrBase) |

The old names still work with `USE_DEPRECATED_FUNCTIONS=1` (default), except `SCPI_ResultIntBase` and `SCPI_LongToStr`.
