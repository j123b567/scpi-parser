---
title: SCPI_CmdTag()
category: commands
order: 760
---

```c
int32_t
SCPI_CmdTag(
    scpi_t * context);
```

Return `.tag` of the current command from the command table. It allows one callback to handle more commands.

Available only with `USE_COMMAND_TAGS=1`, which is the default.

Usage example
---

```c
static scpi_result_t OUTP_Level(scpi_t * context) {
    int32_t channel = SCPI_CmdTag(context);
    /* ... */
    return SCPI_RES_OK;
}

static const scpi_command_t scpi_commands[] = {
    {.pattern = "OUTPut:A:LEVel", .callback = OUTP_Level, .tag = 0},
    {.pattern = "OUTPut:B:LEVel", .callback = OUTP_Level, .tag = 1},
    SCPI_CMD_LIST_END
};
```
