SCPI parser library v3
===========

![Build status](https://github.com/j123b567/scpi-parser/actions/workflows/main.yml/badge.svg) [![Coverage Status](https://coveralls.io/repos/j123b567/scpi-parser/badge.svg?branch=master&service=github)](https://coveralls.io/github/j123b567/scpi-parser?branch=master)

Documentation
--------
Documentation is available at [http://j123b567.github.io/scpi-parser](http://j123b567.github.io/scpi-parser).

Examples
--------
Library contains several [examples](https://github.com/j123b567/scpi-parser/tree/master/examples) of usage but please note, that this code is just for educational purpose and not production ready.
Examples are from several contributors. `test-interactive`, `test-interactive-cxx`, `test-parser`, `test-tcp` and `test-tcp-srq` are compiled in CI. `test-LwIP-netconn`, `test-vxi11` and `test-CVI_w_GUI` are not, and the project file of `test-CVI_w_GUI` is outdated.

The core library itself is well tested by unit tests and integration tests, also with address and undefined behavior sanitizers, and by fuzzing. It tries to be SCPI-99 compliant as much as possible.

Migration from v2
--------
Version 3 follows IEEE 488.2 and SCPI-99 more strictly. Existing command tables work, but rebuild the application with the new headers and check these changes:

* Responses end with LF instead of CR LF. Use `SCPI_LINE_ENDING=LINE_ENDING_CRLF` for the old behavior.
* A lone CR does not terminate a message.
* Commands are executed as they arrive, before the rest of the message is received. Pointers to parameter data are valid only in the command callback.
* Integer and boolean parameters are rounded, not truncated. Out of range values give error -222.
* Infinity and NaN in responses are `9.9E+37`, `-9.9E+37` and `9.91E+37`. The exponent is an upper case `E`.
* Syntax errors have specific codes instead of -101. Empty units (`;;`) and trailing commas are errors.
* An optional part with several keywords cannot be given partially: `A[:B:C]` does not match `A:B`.
* `STATus:PRESet` and service requests follow the standards.
* The shared library has the soname `libscpi.so.3`.

Fuzzing
--------
The library has a [libFuzzer](https://llvm.org/docs/LibFuzzer.html) harness in `libscpi/fuzz`. It requires clang with libFuzzer (compiler-rt).

    make -C libscpi fuzz-run FUZZTIME=600

New inputs and crash inputs are written to `libscpi/fuzz/work/`. To fuzz another configuration, run `make -C libscpi clean` first and pass the options in `CPPFLAGS`, e.g. `make -C libscpi fuzz-run CPPFLAGS=-DUSE_MEMORY_ALLOCATION_FREE=0`.

About
--------

[SCPI](http://en.wikipedia.org/wiki/Standard_Commands_for_Programmable_Instruments) Parser library aims to provide parsing ability of SCPI commands on **instrument side**. All commands are defined by its patterns eg: `"STATus:QUEStionable:EVENt?"`.

Source codes are published with open source BSD 2-Clause License.

SCPI parser library is based on these standards

* [SCPI-99](https://www.ivifoundation.org/downloads/SCPI/scpi-99.pdf)
* [IEEE 488.2-2004](http://dx.doi.org/10.1109/IEEESTD.2004.95390)


**SCPI version compliance**
<table>
<tr><td>SCPI version<td>v1999.0</tr>
</table>


**Supported command patterns**
<table>
<tr><th>Feature<th>Pattern example</tr>
<tr><td>Short and long form<td><code>MEASure</code> means <code>MEAS</code> or <code>MEASURE</code> command</tr>
<tr><td>Common command<td><code>*CLS</code></tr>
<tr><td>Compound command<td><code>CONFigure:VOLTage</code></tr>
<tr><td>Query command<td><code>MEASure:VOLTage?</code>, <code>*IDN?</code></tr>
<tr><td>Optional keywords<td><code>MEASure:VOLTage[:DC]?</code></tr>
<tr><td>Nested and repeated optional keywords<td><code>A[:B[:C]]:D</code>, <code>A[:B]:B</code></tr>
<tr><td>Numeric keyword suffix<br>Multiple identical capabilities<td><code>OUTput#:FREQuency</code></tr>
</table>

Large command tables can be divided to subtables, compile with `USE_COMMAND_SUBTABLES=1`. The whole group is skipped at once if its prefix does not match:
```c
static const scpi_command_t voltage_commands[] = {
    {.pattern = "[:LEVel]", .callback = SetVoltage},
    {.pattern = "[:LEVel]?", .callback = GetVoltage},
    {.pattern = ":PROTection#?", .callback = GetProtection},
    SCPI_CMD_LIST_END
};

const scpi_command_t scpi_commands[] = {
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ},
    {.pattern = "OUTPut#:VOLTage", .commands = voltage_commands},
    SCPI_CMD_LIST_END
};
```

See also `MEASure` in `examples/common/scpi-def.c`. The library and the application must be compiled with the same options.

The number of parameters can be checked before the callback is called, compile with `USE_COMMAND_PARAMS=1`:
```c
{.pattern = "SYSTem:VERSion?", .callback = SCPI_SystemVersionQ, .params = SCPI_PARAMS_NONE},
{.pattern = "OUTPut:VOLTage", .callback = SetVoltage, .params = SCPI_PARAMS(1, 2)}, /* or SCPI_PARAMS_EXACT(n), SCPI_PARAMS_MIN(n) */
```

**Supported parameter types**
<table>
<tr><th>Type<th>Example</tr>
<tr><td>Decimal<td><code>10</code>, <code>10.5</code></tr>
<tr><td>Decimal with suffix<td><code>-5.5 V</code>, <code>1.5 KOHM</code></tr>
<tr><td>Hexadecimal<td><code>#HFF</code></tr>
<tr><td>Octal<td><code>#Q77</code></tr>
<tr><td>Binary<td><code>#B11</code></tr>
<tr><td>String<td><code>"text"</code>, <code>'text'</code></tr>
<tr><td>Arbitrary block (definite length only)<td><code>#12AB</code></tr>
<tr><td>Program expression<td><code>(1)</code></tr>
<tr><td>Numeric list<td><code>(1,2:50,80)</code></tr>
<tr><td>Channel list<td><code>(@1!2:3!4,5!6)</code></tr>
<tr><td>Character data<td><code>MINimum</code>, <code>DEFault</code>, <code>INFinity</code></tr>
</table>

`SCPI_ParamNumber` returns the value in the basic unit, e.g. `1.5 KOHM` as 1500 and `SCPI_UNIT_OHM`. Units are defined by the table passed to `SCPI_Init`, e.g. `scpi_units_def`, or your own. Multipliers can be allowed for each unit, a unit without them is accepted only as written:
```c
const scpi_unit_def_t my_units[] = {
    {"V", SCPI_UNIT_VOLT, 1, SCPI_UNIT_MULTIPLIERS_ALL},   /* also MV, UV, KV, ... */
    {"HZ", SCPI_UNIT_HERTZ, 1, SCPI_UNIT_MULTIPLIERS_MEGA}, /* MHZ is mega */
    {"MIN", SCPI_UNIT_SECOND, 60, SCPI_UNIT_MULTIPLIERS_NONE},
    SCPI_UNITS_LIST_END
};
```

Logarithmic units are not converted to linear ones, only to the basic reference: `50 DBUV` is -70 and `SCPI_UNIT_DBV`, `0 DBW` is 30 and `SCPI_UNIT_DBM`. They are enabled by `USE_UNITS_AMPLITUDE`, except `DBM`. The option is off by default on bare metal; set it if your instrument uses logarithmic units, SCPI-99 requires to accept all of them.

The same option enables peak, peak-to-peak and RMS amplitude of voltage and current (SCPI-99 Vol. 1, 7.5.1). They are separate units: `2 MVPP` is 0.002 and `SCPI_UNIT_VOLT_PP`. Always check the returned unit and report `SCPI_ERROR_INVALID_SUFFIX` if the command does not support it.

The accepted syntax is described in [doc/scpi.abnf](doc/scpi.abnf).

**Input processing**

`SCPI_Input` accepts data split at any position and executes each command as soon as its terminator (`;` or LF) arrives. The input buffer must hold the header path and one command with its parameters, not the whole message. Call `SCPI_InputClear` to discard unexecuted input, e.g. when a client disconnects.

Syntax errors are reported with specific codes, e.g. -103 "Invalid separator" or -121 "Invalid character in number".
