---
title: Standard commands
order: 14
---

The library contains callbacks for commands required by IEEE 488.2 and SCPI-99. They work only if they are in your command table.

| Pattern | Callback | Note |
|---------|----------|------|
| `*CLS` | `SCPI_CoreCls` | Clear error queue and event registers |
| `*ESE` | `SCPI_CoreEse` | |
| `*ESE?` | `SCPI_CoreEseQ` | |
| `*ESR?` | `SCPI_CoreEsrQ` | |
| `*IDN?` | `SCPI_CoreIdnQ` | Values from [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init) |
| `*OPC` | `SCPI_CoreOpc` | Sets the OPC bit immediately |
| `*OPC?` | `SCPI_CoreOpcQ` | Always returns 1 |
| `*RST` | `SCPI_CoreRst` | Calls `reset` of the interface |
| `*SRE` | `SCPI_CoreSre` | |
| `*SRE?` | `SCPI_CoreSreQ` | |
| `*STB?` | `SCPI_CoreStbQ` | |
| `*TST?` | `SCPI_CoreTstQ` | Always returns 0 (passed) |
| `*WAI` | `SCPI_CoreWai` | Does nothing |
| `SYSTem:ERRor[:NEXT]?` | `SCPI_SystemErrorNextQ` | |
| `SYSTem:ERRor:COUNt?` | `SCPI_SystemErrorCountQ` | |
| `SYSTem:VERSion?` | `SCPI_SystemVersionQ` | Returns `1999.0` |
| `STATus:OPERation[:EVENt]?` | `SCPI_StatusOperationEventQ` | |
| `STATus:OPERation:CONDition?` | `SCPI_StatusOperationConditionQ` | |
| `STATus:OPERation:ENABle` | `SCPI_StatusOperationEnable` | |
| `STATus:OPERation:ENABle?` | `SCPI_StatusOperationEnableQ` | |
| `STATus:QUEStionable[:EVENt]?` | `SCPI_StatusQuestionableEventQ` | |
| `STATus:QUEStionable:CONDition?` | `SCPI_StatusQuestionableConditionQ` | |
| `STATus:QUEStionable:ENABle` | `SCPI_StatusQuestionableEnable` | |
| `STATus:QUEStionable:ENABle?` | `SCPI_StatusQuestionableEnableQ` | |
| `STATus:PRESet` | `SCPI_StatusPreset` | |

`*OPC`, `*OPC?` and `*WAI` expect that each command is finished when its callback returns. Write your own callbacks if your instrument has overlapped commands. Write also your own `*TST?` if the instrument has a self-test.

`SCPI_Stub` (does nothing) and `SCPI_StubQ` (returns 0) can be used for commands that are not implemented yet.
