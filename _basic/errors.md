---
title: Errors
order: 26
---

Errors are stored in the error queue and read by `SYSTem:ERRor?`. The library reports errors of syntax, commands and parameters. Report your own errors by [`SCPI_ErrorPush()`]({{ site.baseurl }}/api/SCPI_ErrorPush), or by [`SCPI_ErrorPushEx()`]({{ site.baseurl }}/api/SCPI_ErrorPushEx) with additional text:

```c
SCPI_ErrorPushEx(context, SCPI_ERROR_DATA_OUT_OF_RANGE, "max 10", 0);
/* SYSTem:ERRor? returns -222,"Data out of range;max 10" */
```

Each error also sets a bit of the [Standard Event Status Register]({{ site.baseurl }}/basic/registers) and calls the `error` callback of the interface.

If the queue is full, the last error is replaced by -350 "Queue overflow".

User errors
---

Device-specific errors have positive numbers. Define them in `scpi_user_config.h` and compile everything with `SCPI_USER_CONFIG` defined:

```c
#define USE_USER_ERROR_LIST 1
#define LIST_OF_USER_ERRORS \
    X(MY_ERROR_OVERHEATED, 100, "Overheated") \
    X(MY_ERROR_FAN, 101, "Fan failure")
```

List of errors
---

Errors marked in the column "Minimal" are available also with `USE_FULL_ERROR_LIST=0`.

| Code | Constant | Description | Minimal |
|------|----------|-------------|---------|
| 0 | `SCPI_ERROR_NO_ERROR` | No error | yes |
| -100 | `SCPI_ERROR_COMMAND` | Command error |  |
| -101 | `SCPI_ERROR_INVALID_CHARACTER` | Invalid character | yes |
| -102 | `SCPI_ERROR_SYNTAX` | Syntax error | yes |
| -103 | `SCPI_ERROR_INVALID_SEPARATOR` | Invalid separator | yes |
| -104 | `SCPI_ERROR_DATA_TYPE_ERROR` | Data type error | yes |
| -105 | `SCPI_ERROR_GET_NOT_ALLOWED` | GET not allowed |  |
| -108 | `SCPI_ERROR_PARAMETER_NOT_ALLOWED` | Parameter not allowed | yes |
| -109 | `SCPI_ERROR_MISSING_PARAMETER` | Missing parameter | yes |
| -110 | `SCPI_ERROR_COMMAND_HEADER` | Command header error |  |
| -111 | `SCPI_ERROR_HEADER_SEPARATOR` | Header separator error | yes |
| -112 | `SCPI_ERROR_PRG_MNEMONIC_TOO_LONG` | Program mnemonic too long |  |
| -113 | `SCPI_ERROR_UNDEFINED_HEADER` | Undefined header | yes |
| -114 | `SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE` | Header suffix out of range | yes |
| -115 | `SCPI_ERROR_UNEXP_NUM_OF_PARAMETER` | Unexpected number of parameters |  |
| -120 | `SCPI_ERROR_NUMERIC_DATA_ERROR` | Numeric data error |  |
| -121 | `SCPI_ERROR_INVAL_CHAR_IN_NUMBER` | Invalid character in number | yes |
| -123 | `SCPI_ERROR_EXPONENT_TOO_LONG` | Exponent too large | yes |
| -124 | `SCPI_ERROR_TOO_MANY_DIGITS` | Too many digits | yes |
| -128 | `SCPI_ERROR_NUMERIC_DATA_NOT_ALLOWED` | Numeric data not allowed |  |
| -130 | `SCPI_ERROR_SUFFIX_ERROR` | Suffix error |  |
| -131 | `SCPI_ERROR_INVALID_SUFFIX` | Invalid suffix | yes |
| -134 | `SCPI_ERROR_SUFFIX_TOO_LONG` | Suffix too long | yes |
| -138 | `SCPI_ERROR_SUFFIX_NOT_ALLOWED` | Suffix not allowed | yes |
| -140 | `SCPI_ERROR_CHARACTER_DATA_ERROR` | Character data error |  |
| -141 | `SCPI_ERROR_INVAL_CHARACTER_DATA` | Invalid character data |  |
| -144 | `SCPI_ERROR_CHARACTER_DATA_TOO_LONG` | Character data too long |  |
| -148 | `SCPI_ERROR_CHARACTER_DATA_NOT_ALLOWED` | Character data not allowed |  |
| -150 | `SCPI_ERROR_STRING_DATA_ERROR` | String data error |  |
| -151 | `SCPI_ERROR_INVALID_STRING_DATA` | Invalid string data | yes |
| -158 | `SCPI_ERROR_STRING_DATA_NOT_ALLOWED` | String data not allowed |  |
| -160 | `SCPI_ERROR_BLOCK_DATA_ERROR` | Block data error |  |
| -161 | `SCPI_ERROR_INVALID_BLOCK_DATA` | Invalid block data | yes |
| -168 | `SCPI_ERROR_BLOCK_DATA_NOT_ALLOWED` | Block data not allowed |  |
| -170 | `SCPI_ERROR_EXPRESSION_PARSING_ERROR` | Expression error | yes |
| -171 | `SCPI_ERROR_INVAL_EXPRESSION` | Invalid expression | yes |
| -178 | `SCPI_ERROR_EXPRESSION_DATA_NOT_ALLOWED` | Expression data not allowed |  |
| -180 | `SCPI_ERROR_MACRO_DEFINITION_ERROR` | Macro error |  |
| -181 | `SCPI_ERROR_INVAL_OUTSIDE_MACRO_DEF` | Invalid outside macro definition |  |
| -183 | `SCPI_ERROR_INVAL_INSIDE_MACRO_DEF` | Invalid inside macro definition |  |
| -184 | `SCPI_ERROR_MACRO_PARAMETER_ERROR` | Macro parameter error |  |
| -200 | `SCPI_ERROR_EXECUTION_ERROR` | Execution error | yes |
| -201 | `SCPI_ERROR_INVAL_WHILE_IN_LOCAL` | Invalid while in local |  |
| -202 | `SCPI_ERROR_SETTINGS_LOST_DUE_TO_RTL` | Settings lost due to rtl |  |
| -203 | `SCPI_ERROR_COMMAND_PROTECTED` | Command protected |  |
| -210 | `SCPI_ERROR_TRIGGER_ERROR` | Trigger error |  |
| -211 | `SCPI_ERROR_TRIGGER_IGNORED` | Trigger ignored |  |
| -212 | `SCPI_ERROR_ARM_IGNORED` | Arm ignored |  |
| -213 | `SCPI_ERROR_INIT_IGNORED` | Init ignored |  |
| -214 | `SCPI_ERROR_TRIGGER_DEADLOCK` | Trigger deadlock |  |
| -215 | `SCPI_ERROR_ARM_DEADLOCK` | Arm deadlock |  |
| -220 | `SCPI_ERROR_PARAMETER_ERROR` | Parameter error |  |
| -221 | `SCPI_ERROR_SETTINGS_CONFLICT` | Settings conflict |  |
| -222 | `SCPI_ERROR_DATA_OUT_OF_RANGE` | Data out of range | yes |
| -223 | `SCPI_ERROR_TOO_MUCH_DATA` | Too much data | yes |
| -224 | `SCPI_ERROR_ILLEGAL_PARAMETER_VALUE` | Illegal parameter value | yes |
| -225 | `SCPI_ERROR_OUT_OF_MEMORY_FOR_REQ_OP` | Out of memory |  |
| -226 | `SCPI_ERROR_LISTS_NOT_SAME_LENGTH` | Lists not same length |  |
| -230 | `SCPI_ERROR_DATA_CORRUPT` | Data corrupt or stale |  |
| -231 | `SCPI_ERROR_DATA_QUESTIONABLE` | Data questionable |  |
| -233 | `SCPI_ERROR_INVAL_VERSION` | Invalid version |  |
| -240 | `SCPI_ERROR_HARDWARE_ERROR` | Hardware error |  |
| -241 | `SCPI_ERROR_HARDWARE_MISSING` | Hardware missing |  |
| -250 | `SCPI_ERROR_MASS_STORAGE_ERROR` | Mass storage error |  |
| -251 | `SCPI_ERROR_MISSING_MASS_STORAGE` | Missing mass storage |  |
| -252 | `SCPI_ERROR_MISSING_MASS_MEDIA` | Missing media |  |
| -253 | `SCPI_ERROR_CORRUPT_MEDIA` | Corrupt media |  |
| -254 | `SCPI_ERROR_MEDIA_FULL` | Media full |  |
| -255 | `SCPI_ERROR_DIRECTORY_FULL` | Directory full |  |
| -256 | `SCPI_ERROR_FILE_NAME_NOT_FOUND` | File name not found |  |
| -257 | `SCPI_ERROR_FILE_NAME_ERROR` | File name error |  |
| -258 | `SCPI_ERROR_MEDIA_PROTECTED` | Media protected |  |
| -260 | `SCPI_ERROR_EXPRESSION_EXECUTING_ERROR` | Expression error |  |
| -261 | `SCPI_ERROR_MATH_ERROR_IN_EXPRESSION` | Math error in expression |  |
| -270 | `SCPI_ERROR_MACRO_UNDEF_EXEC_ERROR` | Macro error |  |
| -271 | `SCPI_ERROR_MACRO_SYNTAX_ERROR` | Macro syntax error |  |
| -272 | `SCPI_ERROR_MACRO_EXECUTION_ERROR` | Macro execution error |  |
| -273 | `SCPI_ERROR_ILLEGAL_MACRO_LABEL` | Illegal macro label |  |
| -274 | `SCPI_ERROR_IMPROPER_USED_MACRO_PARAM` | Macro parameter error |  |
| -275 | `SCPI_ERROR_MACRO_DEFINITION_TOO_LONG` | Macro definition too long |  |
| -276 | `SCPI_ERROR_MACRO_RECURSION_ERROR` | Macro recursion error |  |
| -277 | `SCPI_ERROR_MACRO_REDEF_NOT_ALLOWED` | Macro redefinition not allowed |  |
| -278 | `SCPI_ERROR_MACRO_HEADER_NOT_FOUND` | Macro header not found |  |
| -280 | `SCPI_ERROR_PROGRAM_ERROR` | Program error |  |
| -281 | `SCPI_ERROR_CANNOT_CREATE_PROGRAM` | Cannot create program |  |
| -282 | `SCPI_ERROR_ILLEGAL_PROGRAM_NAME` | Illegal program name |  |
| -283 | `SCPI_ERROR_ILLEGAL_VARIABLE_NAME` | Illegal variable name |  |
| -284 | `SCPI_ERROR_PROGRAM_CURRENTLY_RUNNING` | Program currently running |  |
| -285 | `SCPI_ERROR_PROGRAM_SYNTAX_ERROR` | Program syntax error |  |
| -286 | `SCPI_ERROR_PROGRAM_RUNTIME_ERROR` | Program runtime error |  |
| -290 | `SCPI_ERROR_MEMORY_USE_ERROR` | Memory use error |  |
| -291 | `SCPI_ERROR_OUT_OF_MEMORY` | Out of memory |  |
| -292 | `SCPI_ERROR_REF_NAME_DOES_NOT_EXIST` | Referenced name does not exist |  |
| -293 | `SCPI_ERROR_REF_NAME_ALREADY_EXISTS` | Referenced name already exists |  |
| -294 | `SCPI_ERROR_INCOMPATIBLE_TYPE` | Incompatible type |  |
| -300 | `SCPI_ERROR_DEVICE_ERROR` | Device specific error |  |
| -310 | `SCPI_ERROR_SYSTEM_ERROR` | System error | yes |
| -311 | `SCPI_ERROR_MEMORY_ERROR` | Memory error |  |
| -312 | `SCPI_ERROR_PUD_MEMORY_LOST` | PUD memory lost |  |
| -313 | `SCPI_ERROR_CALIBRATION_MEMORY_LOST` | Calibration memory lost |  |
| -314 | `SCPI_ERROR_SAVE_RECALL_MEMORY_LOST` | Save/recall memory lost |  |
| -315 | `SCPI_ERROR_CONFIGURATION_MEMORY_LOST` | Configuration memory lost |  |
| -320 | `SCPI_ERROR_STORAGE_FAULT` | Storage fault |  |
| -321 | `SCPI_ERROR_OUT_OF_DEVICE_MEMORY` | Out of memory |  |
| -330 | `SCPI_ERROR_SELF_TEST_FAILED` | Self-test failed |  |
| -340 | `SCPI_ERROR_CALIBRATION_FAILED` | Calibration failed |  |
| -350 | `SCPI_ERROR_QUEUE_OVERFLOW` | Queue overflow | yes |
| -360 | `SCPI_ERROR_COMMUNICATION_ERROR` | Communication error |  |
| -361 | `SCPI_ERROR_PARITY_ERROR_IN_CMD_MSG` | Parity error in program message |  |
| -362 | `SCPI_ERROR_FRAMING_ERROR_IN_CMD_MSG` | Framing error in program message |  |
| -363 | `SCPI_ERROR_INPUT_BUFFER_OVERRUN` | Input buffer overrun | yes |
| -365 | `SCPI_ERROR_TIME_OUT` | Time out error |  |
| -400 | `SCPI_ERROR_QUERY_ERROR` | Query error | yes |
| -410 | `SCPI_ERROR_QUERY_INTERRUPTED` | Query INTERRUPTED | yes |
| -420 | `SCPI_ERROR_QUERY_UNTERMINATED` | Query UNTERMINATED | yes |
| -430 | `SCPI_ERROR_QUERY_DEADLOCKED` | Query DEADLOCKED | yes |
| -440 | `SCPI_ERROR_QUERY_UNTERM_INDEF_RESP` | Query UNTERMINATED after indefinite response | yes |
| -500 | `SCPI_ERROR_POWER_ON` | Power on |  |
| -600 | `SCPI_ERROR_USER_REQUEST` | User request |  |
| -700 | `SCPI_ERROR_REQUEST_CONTROL` | Request control |  |
| -800 | `SCPI_ERROR_OPERATION_COMPLETE` | Operation complete |  |
