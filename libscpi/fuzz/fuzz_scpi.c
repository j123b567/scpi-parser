/*-
 * BSD 2-Clause License
 *
 * Copyright (c) 2012-2018, Jan Breuer
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice, this
 *   list of conditions and the following disclaimer.
 *
 * * Redistributions in binary form must reproduce the above copyright notice,
 *   this list of conditions and the following disclaimer in the documentation
 *   and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * libFuzzer harness. Every parsed value is written back by a SCPI_Result*
 * function, so the response formatting is fuzzed too.
 *
 * Input: byte 0 selects the SCPI_Input chunk size (1 to 64), bit 0 of byte 1
 * selects SCPI_Parse on an exact size buffer instead of SCPI_Input, the rest
 * is the SCPI message.
 *
 * C99, built only by clang with libFuzzer.
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "scpi/scpi.h"

#ifndef FUZZ_INPUT_BUFFER_LENGTH
#define FUZZ_INPUT_BUFFER_LENGTH 256
#endif

#ifndef FUZZ_ERROR_QUEUE_SIZE
#define FUZZ_ERROR_QUEUE_SIZE 4
#endif

#define ARRAY_SIZE 5

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size);

static size_t fuzz_write(scpi_t * context, const char * data, size_t len) {
    (void) context;
    (void) data;
    return len;
}

static scpi_result_t fuzz_flush(scpi_t * context) {
    (void) context;
    return SCPI_RES_OK;
}

static int fuzz_error(scpi_t * context, int_fast16_t err) {
    (void) context;
    (void) err;
    return 0;
}

static scpi_result_t fuzz_control(scpi_t * context, scpi_ctrl_name_t ctrl, scpi_reg_val_t val) {
    (void) context;
    (void) ctrl;
    (void) val;
    return SCPI_RES_OK;
}

static scpi_result_t fuzz_reset(scpi_t * context) {
    (void) context;
    return SCPI_RES_OK;
}

static scpi_interface_t fuzz_interface = {
    fuzz_error,
    fuzz_write,
    fuzz_control,
    fuzz_flush,
    fuzz_reset,
};

static const scpi_choice_def_t trigger_source[] = {
    {"BUS", 5},
    {"IMMediate", 6},
    {"EXTernal", 7},
    {"auto", 8},
    SCPI_CHOICE_LIST_END
};

static scpi_result_t ParamInt32(scpi_t * context) {
    int32_t val;
    while (SCPI_ParamInt32(context, &val, FALSE)) {
        SCPI_ResultInt32(context, val);
    }
    return SCPI_ParamErrorOccurred(context) ? SCPI_RES_ERR : SCPI_RES_OK;
}

static scpi_result_t ParamUInt32(scpi_t * context) {
    uint32_t val;
    while (SCPI_ParamUInt32(context, &val, FALSE)) {
        SCPI_ResultUInt32Base(context, val, 16);
        SCPI_ResultUInt32Base(context, val, 8);
        SCPI_ResultUInt32Base(context, val, 2);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamInt64(scpi_t * context) {
    int64_t val;
    char str[8];
    while (SCPI_ParamInt64(context, &val, FALSE)) {
        SCPI_ResultInt64(context, val);
        SCPI_Int64ToStr(val, str, sizeof (str));
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamUInt64(scpi_t * context) {
    uint64_t val;
    char str[8];
    while (SCPI_ParamUInt64(context, &val, FALSE)) {
        SCPI_ResultUInt64Base(context, val, 16);
        SCPI_ResultUInt64Base(context, val, 2);
        SCPI_ResultUInt64Base(context, val, 8);
        SCPI_ResultUInt64(context, val);
        SCPI_UInt64ToStrBase(val, str, sizeof (str), 2);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamFloat(scpi_t * context) {
    float val;
    while (SCPI_ParamFloat(context, &val, FALSE)) {
        SCPI_ResultFloat(context, val);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamDouble(scpi_t * context) {
    double val;
    while (SCPI_ParamDouble(context, &val, FALSE)) {
        SCPI_ResultDouble(context, val);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamBool(scpi_t * context) {
    scpi_bool_t val;
    while (SCPI_ParamBool(context, &val, FALSE)) {
        SCPI_ResultBool(context, val);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamChoice(scpi_t * context) {
    int32_t val;
    while (SCPI_ParamChoice(context, trigger_source, &val, FALSE)) {
        SCPI_ResultChoice(context, trigger_source, val);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamCharacters(scpi_t * context) {
    const char * val;
    size_t len;
    while (SCPI_ParamCharacters(context, &val, &len, FALSE)) {
        SCPI_ResultCharacters(context, val, len);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamCopyText(scpi_t * context) {
    char small[4 + 1];
    char big[300 + 1];
    size_t len;
    if (SCPI_ParamCopyText(context, small, sizeof (small) - 1, &len, FALSE)) {
        small[len] = '\0';
        SCPI_ResultText(context, small);
    }
    if (SCPI_ParamCopyText(context, big, sizeof (big) - 1, &len, FALSE)) {
        big[len] = '\0';
        SCPI_ResultText(context, big);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamArbitraryBlock(scpi_t * context) {
    const char * val;
    size_t len;
    while (SCPI_ParamArbitraryBlock(context, &val, &len, FALSE)) {
        SCPI_ResultArbitraryBlock(context, val, len);
        SCPI_ResultArbitraryBlockHeader(context, len);
        SCPI_ResultArbitraryBlockData(context, val, len / 2);
        SCPI_ResultArbitraryBlockData(context, val + len / 2, len - len / 2);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamNumber(scpi_t * context) {
    scpi_number_t val;
    char str[16];
    while (SCPI_ParamNumber(context, scpi_special_numbers_def, &val, FALSE)) {
        SCPI_NumberToStr(context, scpi_special_numbers_def, &val, str, sizeof (str));
        SCPI_ResultMnemonic(context, str);
        SCPI_NumberToStr(context, scpi_special_numbers_def, &val, str, 3);
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamGeneric(scpi_t * context) {
    scpi_parameter_t param;
    int32_t i32;
    uint32_t u32;
    int64_t i64;
    uint64_t u64;
    float f;
    double d;
    while (SCPI_Parameter(context, &param, FALSE)) {
        SCPI_ParamIsValid(&param);
        SCPI_ParamIsNumber(&param, TRUE);
        SCPI_ParamIsNumber(&param, FALSE);
        if (SCPI_ParamToInt32(context, &param, &i32)) {
            SCPI_ResultInt32(context, i32);
        }
        if (SCPI_ParamToUInt32(context, &param, &u32)) {
            SCPI_ResultUInt32(context, u32);
        }
        if (SCPI_ParamToInt64(context, &param, &i64)) {
            SCPI_ResultInt64(context, i64);
        }
        if (SCPI_ParamToUInt64(context, &param, &u64)) {
            SCPI_ResultUInt64(context, u64);
        }
        if (SCPI_ParamToFloat(context, &param, &f)) {
            SCPI_ResultFloat(context, f);
        }
        if (SCPI_ParamToDouble(context, &param, &d)) {
            SCPI_ResultDouble(context, d);
        }
        if (SCPI_ParamToChoice(context, &param, trigger_source, &i32)) {
            SCPI_ResultInt32(context, i32);
        }
    }
    return SCPI_RES_OK;
}

static scpi_result_t ParamArray(scpi_t * context) {
    int32_t i32[ARRAY_SIZE];
    uint32_t u32[ARRAY_SIZE];
    int64_t i64[ARRAY_SIZE];
    uint64_t u64[ARRAY_SIZE];
    float f[ARRAY_SIZE];
    double d[ARRAY_SIZE];
    size_t n;
    int32_t sel = 0;
    scpi_array_format_t format;
    SCPI_ParamInt32(context, &sel, FALSE);
    if (sel < 0) {
        sel = 0;
    }
    format = (scpi_array_format_t) ((sel / 6) % 3);
    switch (sel % 6) {
        case 0:
            if (SCPI_ParamArrayInt32(context, i32, ARRAY_SIZE, &n, SCPI_FORMAT_ASCII, FALSE)) {
                SCPI_ResultArrayInt32(context, i32, n, format);
            }
            break;
        case 1:
            if (SCPI_ParamArrayUInt32(context, u32, ARRAY_SIZE, &n, SCPI_FORMAT_ASCII, FALSE)) {
                SCPI_ResultArrayUInt32(context, u32, n, format);
            }
            break;
        case 2:
            if (SCPI_ParamArrayInt64(context, i64, ARRAY_SIZE, &n, SCPI_FORMAT_ASCII, FALSE)) {
                SCPI_ResultArrayInt64(context, i64, n, format);
            }
            break;
        case 3:
            if (SCPI_ParamArrayUInt64(context, u64, ARRAY_SIZE, &n, SCPI_FORMAT_ASCII, FALSE)) {
                SCPI_ResultArrayUInt64(context, u64, n, format);
            }
            break;
        case 4:
            if (SCPI_ParamArrayFloat(context, f, ARRAY_SIZE, &n, SCPI_FORMAT_ASCII, FALSE)) {
                SCPI_ResultArrayFloat(context, f, n, format);
            }
            break;
        default:
            if (SCPI_ParamArrayDouble(context, d, ARRAY_SIZE, &n, SCPI_FORMAT_ASCII, FALSE)) {
                SCPI_ResultArrayDouble(context, d, n, format);
            }
            break;
    }
    return SCPI_RES_OK;
}

static scpi_result_t ResultArrayQ(scpi_t * context) {
    static const int8_t i8[] = {-1, 2};
    static const uint8_t u8[] = {255, 0};
    static const int16_t i16[] = {-300, 7};
    static const uint16_t u16[] = {65535, 1};
    int32_t format = 0;
    SCPI_ParamInt32(context, &format, FALSE);
    SCPI_ResultArrayInt8(context, i8, 2, (scpi_array_format_t) format);
    SCPI_ResultArrayUInt8(context, u8, 2, (scpi_array_format_t) format);
    SCPI_ResultArrayInt16(context, i16, 2, (scpi_array_format_t) format);
    SCPI_ResultArrayUInt16(context, u16, 2, (scpi_array_format_t) format);
    return SCPI_RES_OK;
}

static scpi_result_t ExprNumericList(scpi_t * context) {
    scpi_parameter_t param;
    scpi_parameter_t from;
    scpi_parameter_t to;
    scpi_bool_t range;
    int32_t i32_from, i32_to;
    double d_from, d_to;
    int i;
    if (!SCPI_Parameter(context, &param, TRUE)) {
        return SCPI_RES_ERR;
    }
    for (i = 0; SCPI_ExprNumericListEntryInt(context, &param, i, &range, &i32_from, &i32_to) == SCPI_EXPR_OK; i++) {
        SCPI_ResultInt32(context, i32_from);
        if (range) {
            SCPI_ResultInt32(context, i32_to);
        }
    }
    for (i = 0; SCPI_ExprNumericListEntryDouble(context, &param, i, &range, &d_from, &d_to) == SCPI_EXPR_OK; i++) {
        SCPI_ResultDouble(context, d_from);
        if (range) {
            SCPI_ResultDouble(context, d_to);
        }
    }
    for (i = 0; SCPI_ExprNumericListEntry(context, &param, i, &range, &from, &to) == SCPI_EXPR_OK; i++) {
    }
    return SCPI_RES_OK;
}

static scpi_result_t ExprChannelList(scpi_t * context) {
    scpi_parameter_t param;
    scpi_bool_t range;
    int32_t from[3], to[3];
    size_t dimensions, d;
    int i;
    if (!SCPI_Parameter(context, &param, TRUE)) {
        return SCPI_RES_ERR;
    }
    SCPI_ExprChannelListEntry(context, &param, 0, &range, NULL, NULL, 0, &dimensions);
    for (i = 0; SCPI_ExprChannelListEntry(context, &param, i, &range, from, to, 3, &dimensions) == SCPI_EXPR_OK; i++) {
        for (d = 0; d < dimensions && d < 3; d++) {
            SCPI_ResultInt32(context, from[d]);
            if (range) {
                SCPI_ResultInt32(context, to[d]);
            }
        }
    }
    return SCPI_RES_OK;
}

static scpi_result_t CommandNumbers(scpi_t * context) {
    int32_t numbers[3] = {0, 0, 0};
    SCPI_CommandNumbers(context, numbers, 3, -1);
    SCPI_ResultInt32(context, numbers[0]);
    SCPI_ResultInt32(context, numbers[1]);
    SCPI_ResultInt32(context, numbers[2]);
    SCPI_ResultBool(context, SCPI_IsCmd(context, "TEST#:NUMbers#"));
    SCPI_ResultBool(context, SCPI_Match("TEST#:NUMbers#", "TEST2:NUM3", 10));
#if USE_COMMAND_TAGS
    SCPI_ResultInt32(context, SCPI_CmdTag(context));
#endif
    return SCPI_RES_OK;
}

static scpi_result_t Register(scpi_t * context) {
    int32_t name = 0;
    int32_t val = 0;
    SCPI_ParamInt32(context, &name, FALSE);
    SCPI_ParamInt32(context, &val, FALSE);
    if (name >= 0 && name < SCPI_REG_COUNT) {
        switch (val & 3) {
            case 0:
                SCPI_RegSet(context, (scpi_reg_name_t) name, (scpi_reg_val_t) val);
                break;
            case 1:
                SCPI_RegSetBits(context, (scpi_reg_name_t) name, (scpi_reg_val_t) val);
                break;
            default:
                SCPI_RegClearBits(context, (scpi_reg_name_t) name, (scpi_reg_val_t) val);
                break;
        }
        SCPI_ResultUInt32(context, SCPI_RegGet(context, (scpi_reg_name_t) name));
    }
    return SCPI_RES_OK;
}

static scpi_result_t Fail(scpi_t * context) {
    (void) context;
    return SCPI_RES_ERR;
}

static scpi_result_t ErrorPush(scpi_t * context) {
    int32_t err = 0;
    const char * info;
    size_t len;
    SCPI_ParamInt32(context, &err, FALSE);
    /* SCPI_ErrorPushEx takes info_len 0 as NUL terminated info */
    if (SCPI_ParamCharacters(context, &info, &len, FALSE) && len > 0) {
        SCPI_ErrorPushEx(context, (int16_t) err, (char *) info, len);
    } else {
        SCPI_ErrorPush(context, (int16_t) err);
    }
    return (err & 1) ? SCPI_RES_ERR : SCPI_RES_OK;
}

#if USE_COMMAND_SUBTABLES
static const scpi_command_t subtable[] = {
    {.pattern = "", .callback = CommandNumbers,},
    {.pattern = "?", .callback = CommandNumbers,},
    {.pattern = "[:DEEP#]:LEVel#?", .callback = CommandNumbers,},
    SCPI_CMD_LIST_END
};
#endif

static const scpi_command_t fuzz_commands[] = {
    {.pattern = "*CLS", .callback = SCPI_CoreCls,},
    {.pattern = "*ESE", .callback = SCPI_CoreEse,},
    {.pattern = "*ESE?", .callback = SCPI_CoreEseQ,},
    {.pattern = "*ESR?", .callback = SCPI_CoreEsrQ,},
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ,},
    {.pattern = "*OPC", .callback = SCPI_CoreOpc,},
    {.pattern = "*OPC?", .callback = SCPI_CoreOpcQ,},
    {.pattern = "*RST", .callback = SCPI_CoreRst,},
    {.pattern = "*SRE", .callback = SCPI_CoreSre,},
    {.pattern = "*SRE?", .callback = SCPI_CoreSreQ,},
    {.pattern = "*STB?", .callback = SCPI_CoreStbQ,},
    {.pattern = "*TST?", .callback = SCPI_CoreTstQ,},
    {.pattern = "*WAI", .callback = SCPI_CoreWai,},
    {.pattern = "SYSTem:ERRor[:NEXT]?", .callback = SCPI_SystemErrorNextQ,},
    {.pattern = "SYSTem:ERRor:COUNt?", .callback = SCPI_SystemErrorCountQ,},
    {.pattern = "SYSTem:VERSion?", .callback = SCPI_SystemVersionQ,},
    {.pattern = "SYSTem:HELP:HEADers?", .callback = SCPI_SystemHelpHeadersQ,},
#if USE_COMMAND_SYNTAX
    {.pattern = "SYSTem:HELP:SYNTax?", .callback = SCPI_SystemHelpSyntaxQ, .syntax = "<command_header>",},
#endif
    {.pattern = "STATus:OPERation[:EVENt]?", .callback = SCPI_StatusOperationEventQ,},
    {.pattern = "STATus:OPERation:CONDition?", .callback = SCPI_StatusOperationConditionQ,},
    {.pattern = "STATus:OPERation:ENABle", .callback = SCPI_StatusOperationEnable,},
    {.pattern = "STATus:OPERation:ENABle?", .callback = SCPI_StatusOperationEnableQ,},
    {.pattern = "STATus:QUEStionable[:EVENt]?", .callback = SCPI_StatusQuestionableEventQ,},
    {.pattern = "STATus:QUEStionable:CONDition?", .callback = SCPI_StatusQuestionableConditionQ,},
    {.pattern = "STATus:QUEStionable:ENABle", .callback = SCPI_StatusQuestionableEnable,},
    {.pattern = "STATus:QUEStionable:ENABle?", .callback = SCPI_StatusQuestionableEnableQ,},
    {.pattern = "STATus:PRESet", .callback = SCPI_StatusPreset,},
    {.pattern = "PARam:INT[32]", .callback = ParamInt32,},
    {.pattern = "PARam:UINT[32]", .callback = ParamUInt32,},
    {.pattern = "PARam:INT64", .callback = ParamInt64,},
    {.pattern = "PARam:UINT64", .callback = ParamUInt64,},
    {.pattern = "PARam:FLOat", .callback = ParamFloat,},
    {.pattern = "PARam:DOUBle", .callback = ParamDouble,},
    {.pattern = "PARam:BOOL", .callback = ParamBool,},
    {.pattern = "PARam:CHOice", .callback = ParamChoice,},
    {.pattern = "PARam:CHARacters", .callback = ParamCharacters,},
    {.pattern = "PARam:TEXT", .callback = ParamCopyText,},
    {.pattern = "PARam:ARBitrary", .callback = ParamArbitraryBlock,},
    {.pattern = "PARam:NUMBer", .callback = ParamNumber,},
    {.pattern = "PARam:GENeric", .callback = ParamGeneric,},
    {.pattern = "PARam:ARRay", .callback = ParamArray,},
    {.pattern = "RESult:ARRay?", .callback = ResultArrayQ,},
    {.pattern = "EXPRession:NUMList", .callback = ExprNumericList,},
    {.pattern = "EXPRession:CHANnel", .callback = ExprChannelList,},
#if USE_COMMAND_TAGS
    {.pattern = "TEST#:NUMbers#", .callback = CommandNumbers, .tag = 42,},
#else
    {.pattern = "TEST#:NUMbers#", .callback = CommandNumbers,},
#endif
    {.pattern = "TEST#:NUMbers#:DEEP#?", .callback = CommandNumbers,},
#if USE_COMMAND_SUBTABLES
    {.pattern = "TEST#[:SUBTable#]", .commands = subtable,},
#endif
    {.pattern = "[OPTional]:NODE[:DEFault]", .callback = ParamGeneric,},
    {.pattern = "REGister", .callback = Register,},
    {.pattern = "ERRor:PUSH", .callback = ErrorPush,},
    {.pattern = "[:SOURce]:VOLTage[:LEVel][:IMMediate]", .callback = ParamGeneric,},
    {.pattern = "FAIL", .callback = Fail,},
#if USE_COMMAND_PARAMS
    {.pattern = "PARam:COUNt?", .callback = ParamGeneric, .params = SCPI_PARAMS(1, 2),},
#endif
    {.pattern = "STUB", .callback = SCPI_Stub,},
    {.pattern = "STUB?", .callback = SCPI_StubQ,},
    {.pattern = "NULL:CALLback",},
    SCPI_CMD_LIST_END
};

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size) {
    static scpi_t context;
    static char input_buffer[FUZZ_INPUT_BUFFER_LENGTH];
    static scpi_error_t error_queue[FUZZ_ERROR_QUEUE_SIZE];
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE
    static char error_heap[64];
#endif
    size_t chunk;
    scpi_bool_t parse;

    if (size < 2) {
        return 0;
    }
    chunk = (data[0] % 64) + 1;
    parse = (data[1] & 1) ? TRUE : FALSE;
    data += 2;
    size -= 2;

    SCPI_Init(&context, fuzz_commands, &fuzz_interface, scpi_units_def,
            "MANUFACTURER", "MODEL", NULL, "1.0",
            input_buffer, sizeof (input_buffer),
            error_queue, FUZZ_ERROR_QUEUE_SIZE);
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE
    SCPI_InitHeap(&context, error_heap, sizeof (error_heap));
#endif

    if (parse) {
        /* exact size copy, so reads past the message are detected */
        char * message = malloc(size ? size : 1);
        if (message == NULL) {
            return 0;
        }
        memcpy(message, data, size);
        SCPI_Parse(&context, message, size);
        free(message);
    } else {
        while (size > 0) {
            size_t len = size < chunk ? size : chunk;
            SCPI_Input(&context, (const char *) data, len);
            data += len;
            size -= len;
        }
        SCPI_Input(&context, NULL, 0);
    }

    SCPI_ErrorClear(&context);
    return 0;
}
