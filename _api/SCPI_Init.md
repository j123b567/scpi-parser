---
title: SCPI_Init()
category: parser
order: 790
---

```c
void
SCPI_Init(
    scpi_t * context,
    const scpi_command_t * commands,
    scpi_interface_t * interface,
    const scpi_unit_def_t * units,
    const char * idn1,
    const char * idn2,
    const char * idn3,
    const char * idn4,
    char * input_buffer,
    size_t input_buffer_length,
    scpi_error_t * error_queue_data,
    int16_t error_queue_size);
```

Initialize `context`. It must be called before any other function.

* `commands` - table of commands terminated by `SCPI_CMD_LIST_END`
* `interface` - callbacks of the application, see [Basic instrument]({{ site.baseurl }}/basic/instrument)
* `units` - list of units, usually `scpi_units_def`, or `NULL`
* `idn1`, `idn2`, `idn3`, `idn4` - fields of the `*IDN?` response: manufacturer, model, serial number and firmware version. `NULL` is reported as `0`
* `input_buffer`, `input_buffer_length` - buffer for [`SCPI_Input()`]({{ site.baseurl }}/api/SCPI_Input). It can be `NULL` and 0 if only [`SCPI_Parse()`]({{ site.baseurl }}/api/SCPI_Parse) is used
* `error_queue_data`, `error_queue_size` - array for the error queue, at least 2 items

Only pointers are stored, so all data must exist as long as the context is used.

To initialize a context again, call [`SCPI_ErrorClear()`]({{ site.baseurl }}/api/SCPI_ErrorClear) first to free device-dependent error information. `context->user_context` is cleared, set it after the initialization.
