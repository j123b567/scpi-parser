---
title: Version history
layout: page
order: 100
---

Version v3.0.0 2026-12-22
---

* stricter conformance to IEEE 488.2 and SCPI-99, see [migration from v2]({{ site.baseurl }}/basic/migration-v3)
* incremental input, each command is executed as soon as it is received
* specific error codes for syntax errors
* faster command matching, nested and repeated optional keywords
* subtables of commands (`USE_COMMAND_SUBTABLES`)
* check of number of parameters (`USE_COMMAND_PARAMS`)
* new functions `SCPI_InputClear`, `SCPI_ResultChoice`, `SCPI_ErrorFree`
* many fixes of memory safety, number parsing and status reporting
* fuzzing and undefined behavior sanitizer in CI

Version v2.4 2026-12-22
---

* integration with Zephyr
* fix compiler warnings

Version v2.3 2024-03-05
---

* user defined status registers
* VXI-11 example, C++ example
* PlatformIO library definition
* library can be compiled by C++ compiler
* fix output of compound queries

Version v2.2 2018-09-05
---

* numeric lists and channel lists
* device-dependent error information
* `STATus:OPERation` registers and condition registers
* 64 bit integers, float, arrays in parameters and results
* context is initialized by arguments of `SCPI_Init`
* all units from IEEE 488.2
* shared library

Version v2.1 2015-08-24
---

* LabWindows/CVI example
* Resolve bug with empty string


Version v2.0 2015-06-24
---

* better AVR support
* implementation of traversal of header tree - it is possible to write `CONF:VOLT:DC 1; AC 2` instead of `CONF:VOLT:DC 1; CONF:VOLT:AC 2`
* resolve issue with multiple commands with result separated by `;`
* add support for Multiple Identical Capabilities - e.g. `OUT:FREQ`, `OUT2:FREQ` by pattern `OUTput#:FREQuency`

Version v2.0_beta1 2015-01-18
---

* parsing more compliant with SCPI-1999
* support all parameter types defined in the spec - separate them and identify them
* support for Arbitrary program data
* support for tagging command patterns (useful for common handler)
* support for extending any parameter type using SCPI_Parameter
* general support for number or text value (e.g. 1, 6, DEF, INF) not limited to one array of special numbers
* support for optional command headers (Richard.hmm)


Version v1.0 released 2013-06-24
---

* support basic command pattern matching (no optional keywords)
* support basic data types (no expressions, no nondecimal numbers, no arbitrary program data, ...)
* last version before refactoring of the parser and before extending parameter handling

