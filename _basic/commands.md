---
title: Command patterns
order: 12
---

Commands are defined by a table terminated by `SCPI_CMD_LIST_END`. The first matching entry is used.

| Pattern | Accepted headers |
|---------|------------------|
| `*CLS` | `*CLS`, `*cls` |
| `MEASure:VOLTage` | `MEAS:VOLT`, `MEASURE:VOLTAGE`, `:meas:voltage`, but not `MEASU:VOLT` |
| `MEASure:VOLTage?` | Query, it is a different command than the one without `?` |
| `MEASure:VOLTage[:DC]?` | `MEAS:VOLT?`, `MEAS:VOLT:DC?` |
| `[:SOURce]:VOLTage` | `VOLT`, `SOUR:VOLT` |
| `A[:B[:C]]:D` | `A:D`, `A:B:D`, `A:B:C:D` |
| `A[:B:C]` | `A`, `A:B:C`, but not `A:B` |
| `OUTPut#:FREQuency` | `OUTP:FREQ`, `OUTP3:FREQ` |

* Upper case letters are the short form, the whole keyword is the long form. Case of the received header is ignored.
* Optional keywords are in `[]`, including their colon.
* `#` allows a numeric suffix. Read it by [`SCPI_CommandNumbers()`]({{ site.baseurl }}/api/SCPI_CommandNumbers).

Members of `scpi_command_t`
---

| Member | Description |
|--------|-------------|
| `pattern` | Command pattern |
| `callback` | [Command callback]({{ site.baseurl }}/basic/callback). With `NULL`, the command is accepted and does nothing. |
| `tag` | Any number for the application, see [`SCPI_CmdTag()`]({{ site.baseurl }}/api/SCPI_CmdTag) |
| `commands` | Subtable, only with `USE_COMMAND_SUBTABLES=1` |
| `params` | Allowed number of parameters, only with `USE_COMMAND_PARAMS=1` |

Subtables
---

Large tables can be divided to subtables with a common prefix. If the prefix does not match, the whole subtable is skipped. Compile with `USE_COMMAND_SUBTABLES=1`.

```c
static const scpi_command_t voltage_commands[] = {
    {.pattern = "[:LEVel]", .callback = SetVoltage},
    {.pattern = "[:LEVel]?", .callback = GetVoltage},
    {.pattern = ":PROTection#?", .callback = GetProtection},
    SCPI_CMD_LIST_END
};

static const scpi_command_t scpi_commands[] = {
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ},
    {.pattern = "OUTPut#:VOLTage", .commands = voltage_commands},
    SCPI_CMD_LIST_END
};
```

* Patterns in the subtable start with `:` or `[`. The pattern `""` or `"?"` is the prefix alone.
* `callback` of the entry with a subtable is not used.
* If more prefixes share one subtable, [`SCPI_IsCmd()`]({{ site.baseurl }}/api/SCPI_IsCmd) does not distinguish them.

Number of parameters
---

Number of parameters can be checked before the callback is called. Compile with `USE_COMMAND_PARAMS=1`.

```c
{.pattern = "SYSTem:VERSion?", .callback = SCPI_SystemVersionQ, .params = SCPI_PARAMS_NONE},
{.pattern = "OUTPut:VOLTage", .callback = SetVoltage, .params = SCPI_PARAMS(1, 2)},
```

| Value | Allowed number of parameters |
|-------|------------------------------|
| not set | not checked before the callback |
| `SCPI_PARAMS_NONE` | 0 |
| `SCPI_PARAMS_EXACT(n)` | n |
| `SCPI_PARAMS_MIN(n)` | n or more |
| `SCPI_PARAMS(min, max)` | min to max |

Wrong number gives -109 "Missing parameter" or -108 "Parameter not allowed" and the callback is not called.
