---
title: Basic instrument
order: 10
---

This is a complete instrument. A bigger example is in [`examples/common/scpi-def.c`](https://github.com/j123b567/scpi-parser/blob/master/examples/common/scpi-def.c), you can take it as a template.

```c
#include <stdio.h>
#include <string.h>
#include "scpi/scpi.h"

static scpi_result_t DMM_MeasureVoltageDcQ(scpi_t * context) {
    SCPI_ResultDouble(context, 1.25);
    return SCPI_RES_OK;
}

static const scpi_command_t scpi_commands[] = {
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ},
    {.pattern = "*RST", .callback = SCPI_CoreRst},
    {.pattern = "SYSTem:ERRor[:NEXT]?", .callback = SCPI_SystemErrorNextQ},
    {.pattern = "MEASure:VOLTage:DC?", .callback = DMM_MeasureVoltageDcQ},
    SCPI_CMD_LIST_END
};

static size_t myWrite(scpi_t * context, const char * data, size_t len) {
    (void) context;
    return fwrite(data, 1, len, stdout);
}

static scpi_interface_t scpi_interface = {
    .write = myWrite,
};

#define SCPI_INPUT_BUFFER_LENGTH 256
static char scpi_input_buffer[SCPI_INPUT_BUFFER_LENGTH];

#define SCPI_ERROR_QUEUE_SIZE 17
static scpi_error_t scpi_error_queue_data[SCPI_ERROR_QUEUE_SIZE];

static scpi_t scpi_context;

int main(void) {
    char buffer[10];

    SCPI_Init(&scpi_context,
            scpi_commands,
            &scpi_interface,
            scpi_units_def,
            "MANUFACTURER", "MODEL", NULL, "1.0",
            scpi_input_buffer, SCPI_INPUT_BUFFER_LENGTH,
            scpi_error_queue_data, SCPI_ERROR_QUEUE_SIZE);

    while (fgets(buffer, sizeof (buffer), stdin) != NULL) {
        SCPI_Input(&scpi_context, buffer, strlen(buffer));
    }
    return 0;
}
```

The steps are

1. Fill the table of [commands]({{ site.baseurl }}/basic/commands). SCPI requires also other commands, see [Standard commands]({{ site.baseurl }}/basic/standard).
2. Write [callbacks]({{ site.baseurl }}/basic/callback) of your commands.
3. Fill the interface structure.
4. Initialize the context by [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init).
5. Pass received data to [`SCPI_Input()`]({{ site.baseurl }}/api/SCPI_Input), see [Input processing]({{ site.baseurl }}/basic/input).

Only pointers are stored in the context, so all structures and buffers must exist as long as the context is used. Do not create them as local variables of an initialization function.

Interface callbacks
---

Only `write` is mandatory, others can be `NULL`.

| Callback | Description |
|----------|-------------|
| `size_t write(scpi_t * context, const char * data, size_t len)` | Write response data, return number of bytes written. It is called several times per response. |
| `scpi_result_t flush(scpi_t * context)` | End of a response, send buffered data |
| `int error(scpi_t * context, int_fast16_t error)` | An error was added to the error queue. It is called with 0 when the queue becomes empty. |
| `scpi_result_t control(scpi_t * context, scpi_ctrl_name_t ctrl, scpi_reg_val_t val)` | Send control message. The library uses only `SCPI_CTRL_SRQ` (service request) with the value of the Status Byte. |
| `scpi_result_t reset(scpi_t * context)` | Reset the instrument, called by `*RST` |

User data
---

`context->user_context` is a pointer for the application, e.g. to the instrument state or a client connection. Set it after [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init).

More contexts
---

More contexts can be used, e.g. one for each client. They can share commands, interface and units, but each one needs its own input buffer and error queue. The library does no locking, so one context must not be used by more threads at the same time.

C++
---

The headers can be used in C++. Designated initializers are not available before C++20, use the order `pattern`, `callback`, `tag`:

```cpp
const scpi_command_t scpi_commands[] = {
    {"*IDN?", SCPI_CoreIdnQ, 0},
    SCPI_CMD_LIST_END
};
```
