---
title: Configuration
order: 8
---

Options are preprocessor macros. Define them by compiler options (`-DUSE_FULL_ERROR_LIST=1`), or define `SCPI_USER_CONFIG` and put them to your own file `scpi_user_config.h` in the include path.

**The library and the application must be compiled with the same options.** Options change data types and lists of errors.

Default "OS" means 1 on Windows, Linux, macOS and other UNIX systems, 0 on bare metal systems.

| Option | Default | Description |
|--------|---------|-------------|
| `SCPI_LINE_ENDING` | `LINE_ENDING_LF` | End of response, `LINE_ENDING_LF` or `LINE_ENDING_CRLF`. It has no effect on input. |
| `USE_FULL_ERROR_LIST` | OS | 1 = all SCPI errors, 0 = minimal list, see [Errors]({{ site.baseurl }}/basic/errors) |
| `USE_USER_ERROR_LIST` | 0 | Add own errors from `LIST_OF_USER_ERRORS` |
| `USE_DEVICE_DEPENDENT_ERROR_INFORMATION` | OS | Store additional text with errors |
| `USE_MEMORY_ALLOCATION_FREE` | same as previous | 1 = use `malloc` and `free` for the text, 0 = use memory from [`SCPI_InitHeap()`]({{ site.baseurl }}/api/SCPI_InitHeap) |
| `USE_COMMAND_TAGS` | 1 | Member `.tag` of commands, [`SCPI_CmdTag()`]({{ site.baseurl }}/api/SCPI_CmdTag) |
| `USE_COMMAND_SUBTABLES` | 0 | Member `.commands`, [subtables]({{ site.baseurl }}/basic/commands) of commands |
| `USE_COMMAND_PARAMS` | 0 | Member `.params`, [check of number of parameters]({{ site.baseurl }}/basic/commands) |
| `USE_CUSTOM_REGISTERS` | 0 | Own [status registers]({{ site.baseurl }}/basic/registers) |
| `USE_DEPRECATED_FUNCTIONS` | 1 | Old names of functions, e.g. `SCPI_ParamInt` |
| `USE_CUSTOM_DTOSTRE` | 0 | 1 = use own conversion of floating point numbers instead of `snprintf` |
| `USE_HIDDEN_VISIBILITY` | OS, 0 on Windows | Hide internal symbols of the shared library |

Options of [units]({{ site.baseurl }}/basic/units):

| Option | Default |
|--------|---------|
| `USE_UNITS_ELECTRIC`, `USE_UNITS_FREQUENCY`, `USE_UNITS_POWER` | 1 |
| `USE_UNITS_ANGLE`, `USE_UNITS_DISTANCE`, `USE_UNITS_ELECTRIC_CHARGE_CONDUCTANCE`, `USE_UNITS_ENERGY_FORCE_MASS`, `USE_UNITS_LIGHT`, `USE_UNITS_MAGNETIC`, `USE_UNITS_PARTICLES`, `USE_UNITS_RATIO`, `USE_UNITS_TEMPERATURE`, `USE_UNITS_TIME` | OS |
| `USE_UNITS_IMPERIAL` | 0 |

Availability of functions like `strndup` or `snprintf` is detected in `scpi/cc.h`. The detected `HAVE_XYZ` macros can be defined manually if the detection fails.
