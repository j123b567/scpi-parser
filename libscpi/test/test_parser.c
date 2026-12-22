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

#include <stdio.h>
#include <stdlib.h>
#include "CUnit/Basic.h"

#include "scpi/scpi.h"
#include "../src/fifo_private.h"
#include "../src/scanner_private.h"

/*
 * CUnit Test Suite
 */

static scpi_result_t text_function(scpi_t* context) {
    char param[100];
    size_t param_len;

    if (!SCPI_ParamCopyText(context, param, 100, &param_len, TRUE)) {
        return SCPI_RES_ERR;
    }

    if (!SCPI_ParamCopyText(context, param, 100, &param_len, TRUE)) {
        return SCPI_RES_ERR;
    }

    SCPI_ResultText(context, param);

    return SCPI_RES_OK;
}

static scpi_result_t test_treeA(scpi_t* context) {

    SCPI_ResultInt32(context, 10);

    return SCPI_RES_OK;
}

static scpi_result_t test_treeB(scpi_t* context) {

    SCPI_ResultInt32(context, 20);

    return SCPI_RES_OK;
}

static scpi_result_t test_resultThenFail(scpi_t* context) {
    int32_t value;

    SCPI_ResultInt32(context, 30);

    if (SCPI_ParamInt32(context, &value, TRUE)) {
        return SCPI_RES_ERR;
    }

    return SCPI_RES_OK;
}

static scpi_result_t test_shortBlock(scpi_t* context) {

    SCPI_ResultArbitraryBlockHeader(context, 5);
    SCPI_ResultArbitraryBlockData(context, "AB", 2);

    return SCPI_RES_OK;
}

static scpi_result_t test_valueInBlock(scpi_t* context) {

    SCPI_ResultArbitraryBlockHeader(context, 2);
    SCPI_ResultInt32(context, 1);
    SCPI_ResultArbitraryBlockData(context, "AB", 2);

    return SCPI_RES_OK;
}

static scpi_result_t test_blockInBlock(scpi_t* context) {

    SCPI_ResultArbitraryBlockHeader(context, 5);
    SCPI_ResultArbitraryBlockHeader(context, 1);
    SCPI_ResultArbitraryBlockData(context, "A", 1);

    return SCPI_RES_OK;
}

static scpi_result_t test_longBlock(scpi_t* context) {

    SCPI_ResultArbitraryBlockHeader(context, 1000000000);

    return SCPI_RES_OK;
}

static double test_sample_received = NAN;

static scpi_result_t SCPI_Sample(scpi_t * context) {
    const char * val;
    size_t len;
    if (!SCPI_ParamArbitraryBlock(context, &val, &len, TRUE)) return SCPI_RES_ERR;
    if (len != sizeof(test_sample_received)) return SCPI_RES_ERR;
    memcpy(&test_sample_received, val, sizeof(test_sample_received));
    return SCPI_RES_OK;
}

static const scpi_command_t scpi_commands[] = {
    /* IEEE Mandated Commands (SCPI std V1999.0 4.1.1) */
    { .pattern = "*CLS", .callback = SCPI_CoreCls,},
    { .pattern = "*ESE", .callback = SCPI_CoreEse,},
    { .pattern = "*ESE?", .callback = SCPI_CoreEseQ,},
    { .pattern = "*ESR?", .callback = SCPI_CoreEsrQ,},
    { .pattern = "*IDN?", .callback = SCPI_CoreIdnQ,},
    { .pattern = "*OPC", .callback = SCPI_CoreOpc,},
    { .pattern = "*OPC?", .callback = SCPI_CoreOpcQ,},
    { .pattern = "*RST", .callback = SCPI_CoreRst,},
    { .pattern = "*SRE", .callback = SCPI_CoreSre,},
    { .pattern = "*SRE?", .callback = SCPI_CoreSreQ,},
    { .pattern = "*STB?", .callback = SCPI_CoreStbQ,},
    { .pattern = "*TST?", .callback = SCPI_CoreTstQ,},
    { .pattern = "*WAI", .callback = SCPI_CoreWai,},

    /* Required SCPI commands (SCPI std V1999.0 4.2.1) */
    { .pattern = "SYSTem:ERRor[:NEXT]?", .callback = SCPI_SystemErrorNextQ,},
    { .pattern = "SYSTem:ERRor:COUNt?", .callback = SCPI_SystemErrorCountQ,},
    { .pattern = "SYSTem:VERSion?", .callback = SCPI_SystemVersionQ,},

    { .pattern = "STATus:QUEStionable[:EVENt]?", .callback = SCPI_StatusQuestionableEventQ,},
    { .pattern = "STATus:QUEStionable:CONDition?", .callback = SCPI_StatusQuestionableConditionQ,},
    { .pattern = "STATus:QUEStionable:ENABle", .callback = SCPI_StatusQuestionableEnable,},
    { .pattern = "STATus:QUEStionable:ENABle?", .callback = SCPI_StatusQuestionableEnableQ,},

    {.pattern = "STATus:OPERation[:EVENt]?", .callback = SCPI_StatusOperationEventQ, },
    {.pattern = "STATus:OPERation:CONDition?", .callback = SCPI_StatusOperationConditionQ, },
    {.pattern = "STATus:OPERation:ENABle", .callback = SCPI_StatusOperationEnable, },
    {.pattern = "STATus:OPERation:ENABle?", .callback = SCPI_StatusOperationEnableQ, },

    { .pattern = "STATus:PRESet", .callback = SCPI_StatusPreset,},

    { .pattern = "TEXTfunction?", .callback = text_function,},

    { .pattern = "TEST:TREEA?", .callback = test_treeA,},
    { .pattern = "TEST:TREEB?", .callback = test_treeB,},
    { .pattern = "TEST:NEST:A?", .callback = test_treeA,},
    { .pattern = "TEST:NEST:B?", .callback = test_treeB,},
    { .pattern = "TEST:NUMbers#?", .callback = test_treeA,},
    { .pattern = "TEST:NEST:ERRor?", .callback = test_resultThenFail,},
    { .pattern = "TEST:SHORTblock?", .callback = test_shortBlock,},
    { .pattern = "TEST:VALueinblock?", .callback = test_valueInBlock,},
    { .pattern = "TEST:BLOCkinblock?", .callback = test_blockInBlock,},
    { .pattern = "TEST:LONGblock?", .callback = test_longBlock,},

    { .pattern = "STUB", .callback = SCPI_Stub,},
    { .pattern = "STUB?", .callback = SCPI_StubQ,},
    { .pattern = "TEST:EMPTY?", .callback = SCPI_Stub,},

    { .pattern = "SAMple", .callback = SCPI_Sample,},

    {.pattern = "FORMat[:DATA]", .callback = SCPI_FormatData,},
    {.pattern = "FORMat[:DATA]?", .callback = SCPI_FormatDataQ,},
    {.pattern = "FORMat:BORDer", .callback = SCPI_FormatBorder,},
    {.pattern = "FORMat:BORDer?", .callback = SCPI_FormatBorderQ,},
    SCPI_CMD_LIST_END
};


char output_buffer[1024];
size_t output_buffer_pos = 0;

int_fast16_t err_buffer[128];
size_t err_buffer_pos = 0;

static void output_buffer_clear(void) {
    output_buffer[0] = '\0';
    output_buffer_pos = 0;
}

static size_t output_buffer_write(const char * data, size_t len) {
    memcpy(output_buffer + output_buffer_pos, data, len);
    output_buffer_pos += len;
    output_buffer[output_buffer_pos] = '\0';
    return len;
}

scpi_t scpi_context;

/* set program data of the current command as the parser does */
static void paramData(const char * data, size_t len) {
    scpi_scanner_t s;
    scpi_scan_unit_t u;
    scpi_scan_event_t ev;

    scpiScan_InitData(&s, &u, 0);
    do {
        scpiScan_Run(&s, &u, data, len, TRUE, FALSE, &ev);
    } while (ev.type != SCPI_SCAN_UNIT);
    scpi_context.param_list.data = (char *) data;
    scpi_context.param_list.end = len;
    scpi_context.param_list.elements = u.elements;
    scpiScan_InitData(&scpi_context.param_list.scanner, NULL, 0);
}

static void error_buffer_clear(void) {
    err_buffer[0] = 0;
    err_buffer_pos = 0;

    SCPI_RegClearBits(&scpi_context, SCPI_REG_STB, STB_QMA);
    SCPI_RegSet(&scpi_context, SCPI_REG_ESR, 0);
    SCPI_ErrorClear(&scpi_context);
}

static void error_buffer_add(int_fast16_t err) {
    if (err_buffer_pos < sizeof (err_buffer) / sizeof (err_buffer[0])) {
        err_buffer[err_buffer_pos] = err;
        err_buffer_pos++;
    }
}

static size_t SCPI_Write(scpi_t * context, const char * data, size_t len) {
    (void) context;

    return output_buffer_write(data, len);
}

static scpi_result_t SCPI_Flush(scpi_t * context) {
    (void) context;

    return SCPI_RES_OK;
}

static int SCPI_Error(scpi_t * context, int_fast16_t err) {
    (void) context;

    error_buffer_add(err);

    return 0;
}

scpi_reg_val_t srq_val = 0;

static scpi_result_t SCPI_Control(scpi_t * context, scpi_ctrl_name_t ctrl, scpi_reg_val_t val) {
    (void) context;

    if (SCPI_CTRL_SRQ == ctrl) {
        srq_val = val;
    } else {
        fprintf(stderr, "**CTRL %02x: 0x%X (%d)\r\n", ctrl, val, val);
    }
    return SCPI_RES_OK;
}

scpi_bool_t RST_executed = FALSE;

static scpi_result_t SCPI_Reset(scpi_t * context) {
    (void) context;

    RST_executed = TRUE;
    return SCPI_RES_OK;
}

static scpi_interface_t scpi_interface = {
    .error = SCPI_Error,
    .write = SCPI_Write,
    .control = SCPI_Control,
    .flush = SCPI_Flush,
    .reset = SCPI_Reset,
};

#define SCPI_INPUT_BUFFER_LENGTH 256
static char scpi_input_buffer[SCPI_INPUT_BUFFER_LENGTH];

#define SCPI_ERROR_QUEUE_SIZE 4
static scpi_error_t scpi_error_queue_data[SCPI_ERROR_QUEUE_SIZE];

#define SCPI_ERROR_INFO_HEAP_SIZE 16
static char error_info_heap[SCPI_ERROR_INFO_HEAP_SIZE];

static int init_suite(void) {
    SCPI_Init(&scpi_context,
            scpi_commands,
            &scpi_interface,
            scpi_units_def,
            "MA", "IN", NULL, "VER",
            scpi_input_buffer, SCPI_INPUT_BUFFER_LENGTH,
            scpi_error_queue_data, SCPI_ERROR_QUEUE_SIZE);
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE
    SCPI_InitHeap(&scpi_context,
            error_info_heap, SCPI_ERROR_INFO_HEAP_SIZE);
#endif

    return 0;
}

static int clean_suite(void) {
    return 0;
}

static void testCommandOutsideCallback(void) {
    int32_t numbers[1];
    const scpi_command_t * cmd = scpi_context.param_list.cmd;
    scpi_context.param_list.cmd = NULL;
    CU_ASSERT_FALSE(SCPI_IsCmd(&scpi_context, "*IDN?"));
    CU_ASSERT_FALSE(SCPI_CommandNumbers(&scpi_context, numbers, 1, 1));
    scpi_context.param_list.cmd = cmd;

    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
    CU_ASSERT_FALSE(SCPI_IsCmd(&scpi_context, "*ESE?"));

    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, "*ESE 0,2\n", 9));
    SCPI_ErrorClear(&scpi_context);
    CU_ASSERT_FALSE(SCPI_ParamInt32(&scpi_context, &numbers[0], TRUE));
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 1);
    SCPI_ErrorClear(&scpi_context);
}

static void testCommandsHandling(void) {
#define TEST_INPUT(data, output) {                              \
    SCPI_Input(&scpi_context, data, strlen(data));              \
    CU_ASSERT_STRING_EQUAL(output, output_buffer);              \
}
    output_buffer_clear();
    error_buffer_clear();

    /* Test single command */
    TEST_INPUT("*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    /* Test multiple commands in input buffer */
    TEST_INPUT("*IDN?\r\n*IDN?\r\n*IDN?\r\n*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING "MA,IN,0,VER" SCPI_LINE_ENDING "MA,IN,0,VER" SCPI_LINE_ENDING "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    TEST_INPUT("*IDN?;*IDN?;*IDN?;*IDN?\r\n", "MA,IN,0,VER;MA,IN,0,VER;MA,IN,0,VER;MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    TEST_INPUT("*IDN?;STUB\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    TEST_INPUT("*IDN?;*OPC;*IDN?\r\n", "MA,IN,0,VER;MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    /* Test one command in multiple buffers */
    TEST_INPUT("*IDN?", "");
    TEST_INPUT("\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    /* Test empty command at the beggining, an error, IEEE 488.2 7.3.2 */
    TEST_INPUT(";*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_SYNTAX);
    error_buffer_clear();

    TEST_INPUT(";", "");
    TEST_INPUT("*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_SYNTAX);
    error_buffer_clear();

    /* Test empty command at END */
    TEST_INPUT("*IDN?;", "MA,IN,0,VER");
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, NULL, 0));
    CU_ASSERT_STRING_EQUAL("MA,IN,0,VER" SCPI_LINE_ENDING, output_buffer);
    output_buffer_clear();
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_SYNTAX);
    error_buffer_clear();
    {
        char parse[] = "*IDN?;";
        CU_ASSERT_FALSE(SCPI_Parse(&scpi_context, parse, 6));
        CU_ASSERT_STRING_EQUAL("MA,IN,0,VER" SCPI_LINE_ENDING, output_buffer);
        output_buffer_clear();
        CU_ASSERT_EQUAL(err_buffer_pos, 1);
        error_buffer_clear();
    }

    /* Test empty message */
    TEST_INPUT(" \r\n", "");

    /* Test input "timeout" - input with length == 0 */
    TEST_INPUT("*IDN?", "");
    TEST_INPUT("", "MA,IN,0,VER" SCPI_LINE_ENDING);
    output_buffer_clear();

    /* Test ctree traversal */
    TEST_INPUT("TEST:TREEA?;TREEB?\r\n", "10;20" SCPI_LINE_ENDING);
    output_buffer_clear();

    TEST_INPUT("TEST:TREEA?;:TEXT? \"PARAM1\", \"PARAM2\"\r\n", "10;\"PARAM2\"" SCPI_LINE_ENDING);
    output_buffer_clear();

    TEST_INPUT("TEST:NEST:A?;*OPC;B?\r\n", "10;20" SCPI_LINE_ENDING);
    output_buffer_clear();

    /* Test special characters in parameters */
    TEST_INPUT("TEXT? \"\", \"test\r\n\"\r\n", "\"test\r\n\"" SCPI_LINE_ENDING);
    output_buffer_clear();

    CU_ASSERT_EQUAL(err_buffer_pos, 0);
    error_buffer_clear();
}

static void testErrorHandling(void) {
    output_buffer_clear();
    error_buffer_clear();

#define TEST_ERROR(data, output, expected_result, err_num) {    \
    output_buffer_clear();                                      \
    error_buffer_clear();                                       \
    scpi_bool_t result = SCPI_Input(&scpi_context, data, strlen(data)); \
    CU_ASSERT_STRING_EQUAL(output, output_buffer);              \
    CU_ASSERT_EQUAL(err_buffer[0], err_num);                    \
    CU_ASSERT_EQUAL(result, expected_result);                   \
}

    TEST_ERROR("*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("IDN?\r\n", "", FALSE, SCPI_ERROR_UNDEFINED_HEADER);
    TEST_ERROR("*ESE\r\n", "", FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ERROR("*IDN? 12\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    TEST_ERROR("%%%;*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_INVALID_CHARACTER);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE #H0x1F;*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_INVAL_CHAR_IN_NUMBER);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE #B01010210;*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_INVAL_CHAR_IN_NUMBER);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE\"1\";*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_HEADER_SEPARATOR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE (1;*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_INVAL_EXPRESSION);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE? 1 % 2, 3;*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_INVALID_SEPARATOR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE? %\r\n*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    TEST_ERROR("*IDN? 1,\r\n", "", FALSE, SCPI_ERROR_SYNTAX);
    TEST_ERROR("*ESE 5, ;*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE 1;;*ESE?\r\n", "1" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE?;\r\n", "1" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("*ESE 0\r\n", "", TRUE, 0);
    TEST_ERROR("TEST:TREEA? 1,;TREEB?\r\n", "20" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    SCPI_Input(&scpi_context, "TEST:TREEA? 1,;", 15);
    TEST_ERROR("TREEB?\r\n", "20" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("TEST:TREEA!;TREEB?\r\n", "", FALSE, SCPI_ERROR_INVALID_CHARACTER);
    CU_ASSERT_EQUAL(err_buffer[1], SCPI_ERROR_UNDEFINED_HEADER);
    TEST_ERROR("TEST:)\r\n", "", FALSE, SCPI_ERROR_INVALID_CHARACTER);
    TEST_ERROR("*ESE 5,\r\n*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    TEST_ERROR("*ESE 1,2,\r\n*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYNTAX);
    TEST_ERROR("*ESE? \r\n", "0" SCPI_LINE_ENDING, TRUE, 0);
    SCPI_Input(&scpi_context, "*ESE 1,#15a\n", 12);
    TEST_ERROR("bcd\n", "", FALSE, SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    SCPI_Input(&scpi_context, "*ESE 1,", 7);
    TEST_ERROR("2\n", "", FALSE, SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    TEST_ERROR("*ESE\x0b" "16;*ESE?\f\r\n", "16" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("*ESE\x01" "32 ;*ESE?\x1f\r\n", "32" SCPI_LINE_ENDING, TRUE, 0);
    output_buffer_clear();
    error_buffer_clear();
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE 8\0;*ESE?;*ESE 0\r\n", 22));
    CU_ASSERT_STRING_EQUAL("8" SCPI_LINE_ENDING, output_buffer);
    TEST_ERROR("*ESE?\xa0\r\n", "", FALSE, SCPI_ERROR_INVALID_CHARACTER);
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, "*ESE 1\n", -1));
    CU_ASSERT_FALSE(SCPI_Input(NULL, "*ESE 1\n", 7));
    TEST_ERROR("*ESE?\n", "0" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("*ESE\r2\r;*ESE?\r\r\n", "2" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("*ESE 0\r*ESE?\n", "", FALSE, SCPI_ERROR_INVALID_SEPARATOR);
    TEST_ERROR("*ESE 0\n", "", TRUE, 0);
    SCPI_Input(&scpi_context, "*ESE 4;*ESE?\r", 13);
    TEST_ERROR("\n*ESE 0\n", "4" SCPI_LINE_ENDING, TRUE, 0);
    SCPI_Input(&scpi_context, "%% abc", 6);
    SCPI_Input(&scpi_context, " def", 4);
    TEST_ERROR(";*ESE?\r\n", "0" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_INVALID_CHARACTER);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("TEXT? \"PARAM1\", \"PARAM2\"\r\n", "\"PARAM2\"" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("TEST:TREEA?;:TEXT? 1\n", "10" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ERROR("TEST:EMPTY?;TREEA?\n", "10" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("TEST:EMPTY?\n", "", TRUE, 0);
    TEST_ERROR("TEST:TREEA?;EMPTY?;TREEA?\n", "10;10" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("TEST:SHORT?\n", "#15AB" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYSTEM_ERROR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("TEST:VAL?\n", "#121AB" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYSTEM_ERROR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("TEST:TREEA?;VAL?\n", "10;#121AB" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYSTEM_ERROR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("TEST:BLOC?\n", "#15#11A" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_SYSTEM_ERROR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("TEST:LONG?\n", "", FALSE, SCPI_ERROR_SYSTEM_ERROR);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    TEST_ERROR("TEST:NUM99999999999?\n", "", FALSE, SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE);
    TEST_ERROR("TEST:NUM99999999999:XYZ?\n", "", FALSE, SCPI_ERROR_UNDEFINED_HEADER);
    TEST_ERROR("ABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJ"
            "ABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJ"
            "ABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJ\r\n",
            "", FALSE, SCPI_ERROR_INPUT_BUFFER_OVERRUN);
    TEST_ERROR("*SRE\r\n", "", FALSE, SCPI_ERROR_MISSING_PARAMETER);
    {
        char overrun[300];
        memset(overrun, 'A', sizeof (overrun));
        output_buffer_clear();
        error_buffer_clear();
        SCPI_Input(&scpi_context, "TEXT? \"", 7);
        SCPI_Input(&scpi_context, overrun, sizeof (overrun));
        SCPI_Input(&scpi_context, "\";*IDN?;\"\r\n", 11);
        CU_ASSERT_STRING_EQUAL("", output_buffer);
        CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INPUT_BUFFER_OVERRUN);
        CU_ASSERT_EQUAL(err_buffer_pos, 1);

        memcpy(overrun + sizeof (overrun) - 8, "\n*IDN?\r\n", 8);
        output_buffer_clear();
        error_buffer_clear();
        SCPI_Input(&scpi_context, overrun, sizeof (overrun));
        CU_ASSERT_STRING_EQUAL("MA,IN,0,VER" SCPI_LINE_ENDING, output_buffer);
        CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INPUT_BUFFER_OVERRUN);
        CU_ASSERT_EQUAL(err_buffer_pos, 1);
    }
    TEST_ERROR("*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("TEST:NEST:A?;XX;B?\r\n", "10;20" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_UNDEFINED_HEADER);
    TEST_ERROR("TEST:NUM2147483647?\r\n", "10" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("TEST:NUM2147483648?\r\n", "", FALSE, SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE);
    TEST_ERROR("TEST:NEST:ERR? 1\r\n", "30" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_EXECUTION_ERROR);
    TEST_ERROR("TEST:NEST:ERR?;B?\r\n", "30;20" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ERROR("*ESE 32;*ESE 256;*ESE?\r\n", "32" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ERROR("*ESE -1;*ESE?\r\n", "32" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ERROR("*ESE 255;*ESE?;*ESE 0\r\n", "255" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("*SRE 32;*SRE 300;*SRE?\r\n", "32" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ERROR("*SRE -1;*SRE?;*SRE 0\r\n", "32" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ERROR("STAT:QUES:ENAB 40000;ENAB?\r\n", "7232" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("STAT:QUES:ENAB -5;ENAB?\r\n", "7232" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ERROR("STAT:OPER:ENAB #HFFFF;ENAB?\r\n", "32767" SCPI_LINE_ENDING, TRUE, 0);
    TEST_ERROR("STAT:OPER:ENAB 65536;ENAB?;:STAT:OPER:ENAB 0;:STAT:QUES:ENAB 0\r\n", "32767" SCPI_LINE_ENDING, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);



    /* TODO: SCPI_ERROR_INVALID_SUFFIX
     * TODO: SCPI_ERROR_SUFFIX_NOT_ALLOWED
     * TODO: SCPI_ERROR_EXECUTION_ERROR
     * TODO: SCPI_ERROR_ILLEGAL_PARAMETER_VALUE
     */

    output_buffer_clear();
    error_buffer_clear();
}

static void inputPieces(const char * data, size_t len, size_t first, size_t piece) {
    size_t pos = 0;
    size_t n = first;

    output_buffer_clear();
    error_buffer_clear();
    SCPI_RegSet(&scpi_context, SCPI_REG_ESE, 0);
    while (pos < len) {
        if (n > len - pos) {
            n = len - pos;
        }
        SCPI_Input(&scpi_context, data + pos, (int) n);
        pos += n;
        n = piece;
    }
}

static void testInputSplit(void) {
    static const char * const inputs[][2] = {
        {"*ESE 2;*ESE?\r\n*ESE 0;*ESE? 1\n", "2" SCPI_LINE_ENDING "0" SCPI_LINE_ENDING},
        {"TEXT? \"a;*ESE 1\n\",'b\"\r\n;'\n*ESE?\n", "\"b\"\"\r\n;\"" SCPI_LINE_ENDING "0" SCPI_LINE_ENDING},
        {"TEXT? \"x\",\"\xa0\";*ESE 1\n*ESE?;*ESE 0\n", "1" SCPI_LINE_ENDING},
        {"*ESE 1,#15a\nbc,\n*ESE?\n", "1" SCPI_LINE_ENDING},
        {"SAM #18\n*ESE 1;\n*ESE?\n", "0" SCPI_LINE_ENDING},
        {"*ESE 1,(\n);*ESE?\n", "0" SCPI_LINE_ENDING},
        {"STAT:QUES:ENAB 5;ENAB?;:STAT:OPER:ENAB 3; ENAB?;*ESE?;ENAB?;STAT:QUES:ENAB 0\n", "5;3;0;3" SCPI_LINE_ENDING},
        {"STAT:QUES:ENAB 7;XYZ;ENAB?;*ESE?;:ENAB?\n", "7;0" SCPI_LINE_ENDING},
        {"*ESE\r\r 3\r;*ESE?\r\n*ESE 0\r\n", "3" SCPI_LINE_ENDING},
    };
    char output[sizeof (output_buffer)];
    int_fast16_t errors[sizeof (err_buffer) / sizeof (err_buffer[0])];
    size_t errors_pos;
    size_t i;
    size_t k;
    size_t len;

    for (i = 0; i < sizeof (inputs) / sizeof (inputs[0]); i++) {
        len = strlen(inputs[i][0]);
        inputPieces(inputs[i][0], len, len, len);
        memcpy(output, output_buffer, sizeof (output));
        memcpy(errors, err_buffer, sizeof (errors));
        errors_pos = err_buffer_pos;
        CU_ASSERT_STRING_EQUAL(output, inputs[i][1]);
        CU_ASSERT_EQUAL(scpi_context.buffer.position, 0);

        for (k = 1; k < len; k++) {
            inputPieces(inputs[i][0], len, k, len);
            CU_ASSERT_STRING_EQUAL(output_buffer, output);
            CU_ASSERT_EQUAL(err_buffer_pos, errors_pos);
            CU_ASSERT_EQUAL(memcmp(err_buffer, errors, errors_pos * sizeof (errors[0])), 0);
        }
        inputPieces(inputs[i][0], len, 1, 1);
        CU_ASSERT_STRING_EQUAL(output_buffer, output);
        CU_ASSERT_EQUAL(scpi_context.buffer.position, 0);
        CU_ASSERT_EQUAL(err_buffer_pos, errors_pos);
        CU_ASSERT_EQUAL(memcmp(err_buffer, errors, errors_pos * sizeof (errors[0])), 0);
    }

    inputPieces("*ESE 1,", 7, 7, 7);
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, NULL, 0));
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_SYNTAX);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    inputPieces("*ESE 1,#15ab", 12, 12, 12);
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, NULL, 0));
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INVALID_BLOCK_DATA);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    inputPieces("*ESE 1;*ESE 2, ", 15, 15, 15);
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, NULL, 0));
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_SYNTAX);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
    CU_ASSERT_STRING_EQUAL("1" SCPI_LINE_ENDING, output_buffer);

    {
        char parse[] = "*ESE 2;*ESE 1,";
        output_buffer_clear();
        error_buffer_clear();
        CU_ASSERT_FALSE(SCPI_Parse(&scpi_context, parse, 14));
        CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_SYNTAX);
        CU_ASSERT_EQUAL(err_buffer_pos, 1);
        CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
        CU_ASSERT_STRING_EQUAL("2" SCPI_LINE_ENDING, output_buffer);
    }

    {
        char parse[] = "TEST:TREEA?\r\nTREEB?;*ESE?\n";
        output_buffer_clear();
        error_buffer_clear();
        CU_ASSERT_FALSE(SCPI_Parse(&scpi_context, parse, 26));
        CU_ASSERT_STRING_EQUAL("10" SCPI_LINE_ENDING "2" SCPI_LINE_ENDING, output_buffer);
        CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_UNDEFINED_HEADER);
        CU_ASSERT_EQUAL(err_buffer_pos, 1);
    }

    {
        char parse[] = "TEST:TREEA? 1,;TREEB?";
        output_buffer_clear();
        error_buffer_clear();
        CU_ASSERT_FALSE(SCPI_Parse(&scpi_context, parse, 21));
        CU_ASSERT_STRING_EQUAL("20" SCPI_LINE_ENDING, output_buffer);
        CU_ASSERT_EQUAL(err_buffer_pos, 1);
    }

    inputPieces("TEXT? \"a\",\"b;*ESE 1", 19, 19, 19);
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, NULL, 0));
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INVALID_STRING_DATA);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
    CU_ASSERT_STRING_EQUAL("1" SCPI_LINE_ENDING, output_buffer);

    output_buffer_clear();
    error_buffer_clear();
}

static void testInputUnits(void) {
    char data[SCPI_INPUT_BUFFER_LENGTH * 2];
    size_t i;

    output_buffer_clear();
    error_buffer_clear();
    SCPI_RegSet(&scpi_context, SCPI_REG_ESE, 0);
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE 1;*ESE?;", 13));
    CU_ASSERT_STRING_EQUAL("1", output_buffer);
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
    CU_ASSERT_STRING_EQUAL("1;1" SCPI_LINE_ENDING, output_buffer);

    memcpy(data, "STAT:QUES:ENAB 1", 16);
    for (i = 16; i + 7 + 14 <= sizeof (data); i += 7) {
        memcpy(data + i, ";ENAB 2", 7);
    }
    memcpy(data + i, ";ENAB?;ENAB 0\n", 14);
    i += 14;
    inputPieces(data, i, 5, 5);
    CU_ASSERT_STRING_EQUAL("2" SCPI_LINE_ENDING, output_buffer);
    CU_ASSERT_EQUAL(err_buffer_pos, 0);

    output_buffer_clear();
    error_buffer_clear();
}

static void testInputOverrun(void) {
    char data[SCPI_INPUT_BUFFER_LENGTH + 40];
    size_t i;

#define TEST_OVERRUN(prefix, inner, suffix, output) {           \
    memset(data, 'A', sizeof (data));                           \
    memcpy(data, prefix, strlen(prefix));                       \
    memcpy(data + 100, inner, strlen(inner));                   \
    memcpy(data + sizeof (data) - strlen(suffix), suffix, strlen(suffix)); \
    for (i = 1; i <= sizeof (data); i *= 7) {                   \
        inputPieces(data, sizeof (data), i, i);                 \
        CU_ASSERT_STRING_EQUAL(output, output_buffer);          \
        CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INPUT_BUFFER_OVERRUN); \
        CU_ASSERT_EQUAL(err_buffer_pos, 1);                     \
    }                                                           \
}

    TEST_OVERRUN("TEXT? \"", "\n*ESE 1\n", "\"\n*ESE?\n", "0" SCPI_LINE_ENDING);
    TEST_OVERRUN("TEXT? 'A\"", "\n*ESE 1;''\n", "'\n*ESE?\n", "0" SCPI_LINE_ENDING);
    TEST_OVERRUN("SAM #3280", "\n*ESE 1\n", "\n*ESE?\n", "0" SCPI_LINE_ENDING);
    TEST_OVERRUN("*ESE 1;*ESE?;*IDN? ", "", "\n*ESE?\n", "1" SCPI_LINE_ENDING "1" SCPI_LINE_ENDING);
    inputPieces(data, sizeof (data) - 7, sizeof (data), 1);
    CU_ASSERT_FALSE(SCPI_Input(&scpi_context, NULL, 0));
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
    CU_ASSERT_STRING_EQUAL("1" SCPI_LINE_ENDING "1" SCPI_LINE_ENDING, output_buffer);
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INPUT_BUFFER_OVERRUN);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);
    memcpy(data, "STAT:QUES:ENAB?;*IDN? ", 22);
    memcpy(data + sizeof (data) - 7, "\nENAB?\n", 7);
    inputPieces(data, sizeof (data), sizeof (data), 1);
    CU_ASSERT_STRING_EQUAL("0" SCPI_LINE_ENDING, output_buffer);
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INPUT_BUFFER_OVERRUN);
    CU_ASSERT_EQUAL(err_buffer[1], SCPI_ERROR_UNDEFINED_HEADER);
    CU_ASSERT_EQUAL(err_buffer_pos, 2);

    output_buffer_clear();
    error_buffer_clear();
}

static void testInputClear(void) {
    char overrun[SCPI_INPUT_BUFFER_LENGTH];

    output_buffer_clear();
    error_buffer_clear();
    SCPI_RegSet(&scpi_context, SCPI_REG_ESE, 0);
    SCPI_Input(&scpi_context, "*ESE?;TEXT? \"\n*ESE 1;", 21);
    SCPI_InputClear(&scpi_context);
    SCPI_Input(&scpi_context, "*ESE?\n", 6);
    CU_ASSERT_STRING_EQUAL("0" SCPI_LINE_ENDING "0" SCPI_LINE_ENDING, output_buffer);
    CU_ASSERT_EQUAL(err_buffer_pos, 0);

    memset(overrun, 'A', sizeof (overrun));
    output_buffer_clear();
    SCPI_Input(&scpi_context, overrun, sizeof (overrun));
    SCPI_InputClear(&scpi_context);
    CU_ASSERT_TRUE(SCPI_Input(&scpi_context, "*ESE?\n", 6));
    CU_ASSERT_STRING_EQUAL("0" SCPI_LINE_ENDING, output_buffer);
    CU_ASSERT_EQUAL(err_buffer[0], SCPI_ERROR_INPUT_BUFFER_OVERRUN);
    CU_ASSERT_EQUAL(err_buffer_pos, 1);

    SCPI_InputClear(NULL);
    output_buffer_clear();
    error_buffer_clear();
}

static void testErrorHandlingDeviceDependent(void) {
#define TEST_CMDERR(output) {\
    SCPI_Input(&scpi_context, "SYST:ERR:NEXT?\r\n", strlen("SYST:ERR:NEXT?\r\n"));\
    CU_ASSERT_STRING_EQUAL(output, output_buffer);\
    output_buffer_clear();\
}

    output_buffer_clear();
    error_buffer_clear();

    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test1", 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, NULL, 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, NULL, 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test4", 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test5", 0);

#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
    TEST_CMDERR("-101,\"Invalid character;Test1\"" SCPI_LINE_ENDING);
#else /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
#endif /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
    TEST_CMDERR("-350,\"Queue overflow\"" SCPI_LINE_ENDING);
    TEST_CMDERR("0,\"No error\"" SCPI_LINE_ENDING);

    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test6", 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test7", 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test8", 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test9", 0);
    SCPI_ErrorPushEx(&scpi_context, SCPI_ERROR_INVALID_CHARACTER, "Test10", 0);

#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
    TEST_CMDERR("-101,\"Invalid character;Test6\"" SCPI_LINE_ENDING);
    TEST_CMDERR("-101,\"Invalid character;Test7\"" SCPI_LINE_ENDING);
#if USE_MEMORY_ALLOCATION_FREE
    TEST_CMDERR("-101,\"Invalid character;Test8\"" SCPI_LINE_ENDING);
#else /* USE_MEMORY_ALLOCATION_FREE */
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
#endif /* USE_MEMORY_ALLOCATION_FREE */
#else /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
    TEST_CMDERR("-101,\"Invalid character\"" SCPI_LINE_ENDING);
#endif /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_CMDERR("-350,\"Queue overflow\"" SCPI_LINE_ENDING);
    TEST_CMDERR("0,\"No error\"" SCPI_LINE_ENDING);
}

static void testIEEE4882(void) {
#define TEST_IEEE4882(data, output) {                           \
    SCPI_Input(&scpi_context, data, strlen(data));              \
    CU_ASSERT_STRING_EQUAL(output, output_buffer);              \
    output_buffer_clear();                                      \
}

#define TEST_IEEE4882_REG(reg, expected) {                                     \
    CU_ASSERT_EQUAL(SCPI_RegGet(&scpi_context, (scpi_reg_name_t)(reg)), expected);\
}


#define TEST_IEEE4882_REG_SET(reg, val) {                                      \
    SCPI_RegSet(&scpi_context, reg, val);                                      \
}

    output_buffer_clear();
    error_buffer_clear();

    TEST_IEEE4882("*CLS\r\n", "");
    TEST_IEEE4882("*ESE #H20\r\n", "");
    TEST_IEEE4882("*ESE?\r\n", "32" SCPI_LINE_ENDING);
    {
        char data[] = "*ESE 16;*ESE 123";
        SCPI_Parse(&scpi_context, data, 15);
        TEST_IEEE4882("*ESE?\r\n", "12" SCPI_LINE_ENDING);
        CU_ASSERT_FALSE(SCPI_Parse(&scpi_context, data, -1));
        TEST_IEEE4882("*ESE?\r\n", "12" SCPI_LINE_ENDING);
    }
    TEST_IEEE4882("*ESE #H20\r\n", "");
    TEST_IEEE4882("*ESR?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("*IDN?\r\n", "MA,IN,0,VER" SCPI_LINE_ENDING);
    TEST_IEEE4882("*OPC\r\n", "");
    TEST_IEEE4882("*OPC?\r\n", "1" SCPI_LINE_ENDING);

    TEST_IEEE4882("*SRE #HFF\r\n", "");
    TEST_IEEE4882("*SRE?\r\n", "191" SCPI_LINE_ENDING);
    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("*ESR?\r\n", "1" SCPI_LINE_ENDING);

    srq_val = 0;
    TEST_IEEE4882("ABCD\r\n", ""); /* "Undefined header" cause command error */
    CU_ASSERT_EQUAL(srq_val, (STB_ESR | STB_SRQ | STB_QMA)); /* value of STB as service request */
    TEST_IEEE4882("*STB?\r\n", "100" SCPI_LINE_ENDING); /* Event status register + Service request */
    TEST_IEEE4882("*ESR?\r\n", "32" SCPI_LINE_ENDING); /* Command error */

    TEST_IEEE4882("*STB?\r\n", "68" SCPI_LINE_ENDING); /* Error queue is still not empty */
    TEST_IEEE4882("*ESR?\r\n", "0" SCPI_LINE_ENDING);

    TEST_IEEE4882("SYST:ERR:COUNT?\r\n", "1" SCPI_LINE_ENDING);
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "-113,\"Undefined header;ABCD\"" SCPI_LINE_ENDING);
#else /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "-113,\"Undefined header\"" SCPI_LINE_ENDING);
#endif /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "0,\"No error\"" SCPI_LINE_ENDING);

    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING); /* Error queue is now empty */

    scpi_context.interface->control = NULL;
    srq_val = 0;
    TEST_IEEE4882("ABCD\r\n", ""); /* "Undefined header" cause command error */
    CU_ASSERT_EQUAL(srq_val, 0); /* no control callback */
    TEST_IEEE4882("*STB?\r\n", "100" SCPI_LINE_ENDING); /* Event status register + Service request */
    TEST_IEEE4882("*ESR?\r\n", "32" SCPI_LINE_ENDING); /* Command error */
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "-113,\"Undefined header;ABCD\"" SCPI_LINE_ENDING);
#else /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "-113,\"Undefined header\"" SCPI_LINE_ENDING);
#endif /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    scpi_context.interface->control = SCPI_Control;

    TEST_IEEE4882("TEST:NEST:A?;   XX 1 ;B?\r\n", "10;20" SCPI_LINE_ENDING);
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "-113,\"Undefined header;TEST:NEST:XX 1\"" SCPI_LINE_ENDING);
#else /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_IEEE4882("SYST:ERR:NEXT?\r\n", "-113,\"Undefined header\"" SCPI_LINE_ENDING);
#endif /* USE_DEVICE_DEPENDENT_ERROR_INFORMATION */
    TEST_IEEE4882("*CLS\r\n", "");

    RST_executed = FALSE;
    TEST_IEEE4882("*RST\r\n", "");
    CU_ASSERT_EQUAL(RST_executed, TRUE);

    scpi_context.interface->reset = NULL;
    RST_executed = FALSE;
    TEST_IEEE4882("*RST\r\n", "");
    CU_ASSERT_EQUAL(RST_executed, FALSE);
    scpi_context.interface->reset = SCPI_Reset;


    TEST_IEEE4882("*TST?\r\n", "0" SCPI_LINE_ENDING);

    TEST_IEEE4882("*WAI\r\n", "");

    TEST_IEEE4882("SYSTem:VERSion?\r\n", "1999.0" SCPI_LINE_ENDING);

    TEST_IEEE4882_REG_SET(SCPI_REG_QUES, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_QUESE, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPER, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPERE, 1);
    TEST_IEEE4882("*STB?\r\n", "200" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:PRESet\r\n", "");
    TEST_IEEE4882_REG(SCPI_REG_QUES, 1);
    TEST_IEEE4882_REG(SCPI_REG_OPER, 1);
    TEST_IEEE4882_REG(SCPI_REG_QUESE, 0);
    TEST_IEEE4882_REG(SCPI_REG_OPERE, 0);
    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_QUES, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPER, 0);

    TEST_IEEE4882_REG_SET(SCPI_REG_QUESE, 1);
    TEST_IEEE4882("STATus:QUEStionable:ENABle?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_QUESE, 1);
    TEST_IEEE4882("STATus:QUEStionable:ENABle 2\r\n", "");
    TEST_IEEE4882_REG(SCPI_REG_QUESE, 2);

    TEST_IEEE4882("STATus:QUEStionable:CONDition?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_QUESC, 1);
    TEST_IEEE4882("STATus:QUEStionable:CONDition?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_QUESC, 1);
    TEST_IEEE4882("STATus:QUEStionable:EVENt?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_QUESC, 0);
    TEST_IEEE4882("STATus:QUEStionable:CONDition?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:QUEStionable:EVENt?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_QUES, 1);
    TEST_IEEE4882("STATus:QUEStionable:EVENt?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_QUES, 0);
    TEST_IEEE4882("STATus:QUEStionable:EVENt?\r\n", "0" SCPI_LINE_ENDING);

    TEST_IEEE4882_REG_SET(SCPI_REG_OPERE, 1);
    TEST_IEEE4882("STATus:OPERation:ENABle?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_OPERE, 1);
    TEST_IEEE4882("STATus:OPERation:ENABle 2\r\n", "");
    TEST_IEEE4882_REG(SCPI_REG_OPERE, 2);

    TEST_IEEE4882("STATus:OPERation:CONDition?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPERC, 1);
    TEST_IEEE4882("STATus:OPERation:CONDition?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_OPERC, 1);
    TEST_IEEE4882("STATus:OPERation:EVENt?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPERC, 0);
    TEST_IEEE4882("STATus:OPERation:CONDition?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_OPERC, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPER, 1);
    TEST_IEEE4882("STATus:OPERation:EVENt?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG(SCPI_REG_OPER, 0);
    TEST_IEEE4882("STATus:OPERation:EVENt?\r\n", "0" SCPI_LINE_ENDING);

    TEST_IEEE4882_REG_SET(SCPI_REG_QUESC, 0x8001);
    TEST_IEEE4882("STATus:QUEStionable:CONDition?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:QUEStionable:EVENt?\r\n", "1" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_QUESC, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPER, 0x8000);
    TEST_IEEE4882("STATus:OPERation:EVENt?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPERE, 0xFFFF);
    TEST_IEEE4882_REG(SCPI_REG_OPERE, 0x7FFF);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPERE, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_ESR, 0x100);
    TEST_IEEE4882("*ESR?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_ESE, 0x1FF);
    TEST_IEEE4882_REG(SCPI_REG_ESE, 0xFF);
    TEST_IEEE4882_REG_SET(SCPI_REG_ESE, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_SRE, 0x100);
    TEST_IEEE4882_REG(SCPI_REG_SRE, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_STB, 0x100);
    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:QUEStionable:ENABle 65535;ENABle?\r\n", "32767" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:OPERation:ENABle 65535;ENABle?\r\n", "32767" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:OPERation:ENABle 0\r\n", "");
    TEST_IEEE4882("*CLS;STATus:QUEStionable:ENABle 32767\r\n", "");
    TEST_IEEE4882_REG_SET(SCPI_REG_QUESC, 0x8000);
    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:QUEStionable:ENABle 0\r\n", "");

    TEST_IEEE4882("*SRE 0;*CLS;STATus:QUEStionable:ENABle 256\r\n", "");
    TEST_IEEE4882_REG_SET(SCPI_REG_QUES, 256);
    TEST_IEEE4882("*STB?\r\n", "8" SCPI_LINE_ENDING);
    TEST_IEEE4882("*CLS;STATus:QUEStionable:ENABle 0\r\n", "");
    TEST_IEEE4882_REG_SET(SCPI_REG_QUES, 1);
    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:QUEStionable:ENABle 1\r\n", "");
    TEST_IEEE4882("*STB?\r\n", "8" SCPI_LINE_ENDING);
    TEST_IEEE4882("STATus:QUEStionable:ENABle 0\r\n", "");
    TEST_IEEE4882("*STB?\r\n", "0" SCPI_LINE_ENDING);
    TEST_IEEE4882("*CLS;*ESE 0;*OPC;*ESE 1\r\n", "");
    TEST_IEEE4882("*STB?\r\n", "32" SCPI_LINE_ENDING);
    TEST_IEEE4882("*CLS;*ESE 0\r\n", "");

#if USE_CUSTOM_REGISTERS
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVE, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVPTR, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVC, 1);
    TEST_IEEE4882_REG(SCPI_REG_DEV, 1);
    TEST_IEEE4882_REG(SCPI_REG_QUESC, 0x0200);
    TEST_IEEE4882("STATus:QUEStionable:EVENt?\r\n", "512" SCPI_LINE_ENDING);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVC, 0);
    TEST_IEEE4882_REG(SCPI_REG_DEV, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVE, 0);
    TEST_IEEE4882_REG(SCPI_REG_QUESC, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVPTR, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEV, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVNTR, 1);
    TEST_IEEE4882("STATus:PRESet\r\n", "");
    TEST_IEEE4882_REG(SCPI_REG_DEVE, 0x7FFF);
    TEST_IEEE4882_REG(SCPI_REG_DEVPTR, 0x7FFF);
    TEST_IEEE4882_REG(SCPI_REG_DEVNTR, 0);
    TEST_IEEE4882_REG(SCPI_REG_QUESE, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVC, 4);
    TEST_IEEE4882_REG(SCPI_REG_QUESC, 0x0200);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVC, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVE, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEVPTR, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_DEV, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_TOPC, 1);
    TEST_IEEE4882_REG(SCPI_REG_TOP, 1);
    TEST_IEEE4882_REG_SET(SCPI_REG_TOPC, 0);
    TEST_IEEE4882_REG(SCPI_REG_TOP, 1);
    TEST_IEEE4882("*CLS\r\n", "");
    TEST_IEEE4882_REG(SCPI_REG_TOP, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_BADC, 1);
    TEST_IEEE4882_REG(SCPI_REG_BADC, 1);
#endif

    srq_val = 0;
    TEST_IEEE4882("*SRE 32;*ESE 1;*OPC\r\n", "");
    CU_ASSERT_EQUAL(srq_val, STB_ESR | STB_SRQ);
    srq_val = 0;
    TEST_IEEE4882("STATus:QUEStionable:ENABle 1\r\n", "");
    TEST_IEEE4882_REG_SET(SCPI_REG_QUES, 1);
    CU_ASSERT_EQUAL(srq_val, 0);
    TEST_IEEE4882("*SRE 36\r\n", "");
    CU_ASSERT_EQUAL(srq_val, 0);
    TEST_IEEE4882("*SRE 40\r\n", "");
    CU_ASSERT_EQUAL(srq_val, STB_ESR | STB_QES | STB_SRQ);
    TEST_IEEE4882("*CLS;*SRE 0;*ESE 0;STATus:QUEStionable:ENABle 0\r\n", "");

    TEST_IEEE4882("STUB\r\n", "");
    TEST_IEEE4882("STUB?\r\n", "0" SCPI_LINE_ENDING);

    TEST_IEEE4882_REG(SCPI_REG_COUNT + 1, 0);
    TEST_IEEE4882_REG_SET(SCPI_REG_OPERE, 1);
    TEST_IEEE4882_REG(SCPI_REG_OPERE, 1);
}

#define TEST_ParamInt32(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    int32_t value;                                                                      \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamInt32(&scpi_context, &value, mandatory);                         \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value, expected_value);                                         \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamInt32(void) {
    TEST_ParamInt32("10", TRUE, 10, TRUE, 0);
    TEST_ParamInt32("", FALSE, 0, FALSE, 0);
    TEST_ParamInt32("10.5", TRUE, 11, TRUE, 0);
    TEST_ParamInt32("10.4", TRUE, 10, TRUE, 0);
    TEST_ParamInt32("1e1", TRUE, 10, TRUE, 0);
    TEST_ParamInt32("1 E 1", TRUE, 10, TRUE, 0);
    TEST_ParamInt32("2.6", TRUE, 3, TRUE, 0);
    TEST_ParamInt32("15e-1", TRUE, 2, TRUE, 0);
    TEST_ParamInt32("0.049e2", TRUE, 5, TRUE, 0);
    TEST_ParamInt32("4e-2", TRUE, 0, TRUE, 0);
    TEST_ParamInt32(".5", TRUE, 1, TRUE, 0);
    TEST_ParamInt32("2\vE\f1", TRUE, 20, TRUE, 0);
    TEST_ParamInt32("0e32001", TRUE, 0, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);
    TEST_ParamInt32("1000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e-255", TRUE, 0, FALSE, SCPI_ERROR_TOO_MANY_DIGITS);
    TEST_ParamInt32("-2147483648", TRUE, INT32_MIN, TRUE, 0);
    TEST_ParamInt32("-2147483648.5", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("2147483648", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("-2147483649", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("2147483647.5", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("1e10", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("-2.5", TRUE, -3, TRUE, 0);
    TEST_ParamInt32("-2.4", TRUE, -2, TRUE, 0);
    TEST_ParamInt32("#B101010", TRUE, 42, TRUE, 0);
    TEST_ParamInt32("#H101010", TRUE, 1052688, TRUE, 0);
    TEST_ParamInt32("#Q10", TRUE, 8, TRUE, 0);
    TEST_ParamInt32("#HFFFFFFFF", TRUE, -1, TRUE, 0);
    TEST_ParamInt32("#H100000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("#Q40000000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("#B100000000000000000000000000000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_ParamInt32("", TRUE, 0, FALSE, SCPI_ERROR_MISSING_PARAMETER); /* missing parameter */
    TEST_ParamInt32("abcd", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR); /* Data type error */
    TEST_ParamInt32("10.5V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamInt32("10V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);

    /* test range */
    TEST_ParamInt32("2147483647", TRUE, 2147483647, TRUE, 0);
    TEST_ParamInt32("-2147483647", TRUE, -2147483647, TRUE, 0);
}

#define TEST_ParamUInt32(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    uint32_t value;                                                                     \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamUInt32(&scpi_context, &value, mandatory);                        \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value, expected_value);                                         \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamUInt32(void) {
    TEST_ParamUInt32("10", TRUE, 10, TRUE, 0);
    TEST_ParamUInt32("", FALSE, 0, FALSE, 0);
    TEST_ParamUInt32("10.5", TRUE, 11, TRUE, 0);
    TEST_ParamUInt32("10.4", TRUE, 10, TRUE, 0);
    TEST_ParamUInt32("1e1", TRUE, 10, TRUE, 0);
    TEST_ParamUInt32("1 E 1", TRUE, 10, TRUE, 0);
    TEST_ParamUInt32("2.6", TRUE, 3, TRUE, 0);
    TEST_ParamUInt32("15e-1", TRUE, 2, TRUE, 0);
    TEST_ParamUInt32("0.049e2", TRUE, 5, TRUE, 0);
    TEST_ParamUInt32("4e-2", TRUE, 0, TRUE, 0);
    TEST_ParamUInt32(".5", TRUE, 1, TRUE, 0);
    TEST_ParamUInt32("4294967295.4", TRUE, 4294967295UL, TRUE, 0);
    TEST_ParamUInt32("4294967295.5", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamUInt32("4294967296", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamUInt32("-1", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamUInt32("-0.4", TRUE, 0, TRUE, 0);
    TEST_ParamUInt32("#B101010", TRUE, 42, TRUE, 0);
    TEST_ParamUInt32("#H101010", TRUE, 1052688, TRUE, 0);
    TEST_ParamUInt32("#Q10", TRUE, 8, TRUE, 0);
    TEST_ParamUInt32("#H0FFFFFFFF", TRUE, 0xFFFFFFFFUL, TRUE, 0);
    TEST_ParamUInt32("#Hffffffff", TRUE, 0xFFFFFFFFUL, TRUE, 0);
    TEST_ParamUInt32("#Q37777777777", TRUE, 0xFFFFFFFFUL, TRUE, 0);
    TEST_ParamUInt32("#H1FFFFFFFF", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_ParamUInt32("", TRUE, 0, FALSE, SCPI_ERROR_MISSING_PARAMETER); /* missing parameter */
    TEST_ParamUInt32("abcd", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR); /* Data type error */
    TEST_ParamUInt32("10.5V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamUInt32("10V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);

    /* test range */
    TEST_ParamUInt32("2147483647", TRUE, 2147483647ULL, TRUE, 0);
    TEST_ParamUInt32("4294967295", TRUE, 4294967295ULL, TRUE, 0);
}

#define TEST_ParamInt64(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    int64_t value;                                                                      \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamInt64(&scpi_context, &value, mandatory);                         \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value, expected_value);                                         \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamInt64(void) {
    TEST_ParamInt64("10", TRUE, 10, TRUE, 0);
    TEST_ParamInt64("", FALSE, 0, FALSE, 0);
    TEST_ParamInt64("10.5", TRUE, 11, TRUE, 0);
    TEST_ParamInt64("10.4", TRUE, 10, TRUE, 0);
    TEST_ParamInt64("1e1", TRUE, 10, TRUE, 0);
    TEST_ParamInt64("1 E 1", TRUE, 10, TRUE, 0);
    TEST_ParamInt64("2.6", TRUE, 3, TRUE, 0);
    TEST_ParamInt64("15e-1", TRUE, 2, TRUE, 0);
    TEST_ParamInt64("0.049e2", TRUE, 5, TRUE, 0);
    TEST_ParamInt64("4e-2", TRUE, 0, TRUE, 0);
    TEST_ParamInt64(".5", TRUE, 1, TRUE, 0);
    TEST_ParamInt64("-9223372036854775808", TRUE, INT64_MIN, TRUE, 0);
    TEST_ParamInt64("-9223372036854775808.5", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt64("9223372036854775808", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt64("-9223372036854775809", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt64("-2.5", TRUE, -3, TRUE, 0);
    TEST_ParamInt64("-2.4", TRUE, -2, TRUE, 0);
    TEST_ParamInt64("-0.4", TRUE, 0, TRUE, 0);
    TEST_ParamInt64("1.e1", TRUE, 10, TRUE, 0);
    TEST_ParamInt64("922337203685477580.7e1", TRUE, INT64_C(9223372036854775807), TRUE, 0);
    TEST_ParamInt64("#B101010", TRUE, 42, TRUE, 0);
    TEST_ParamInt64("#H101010", TRUE, 1052688, TRUE, 0);
    TEST_ParamInt64("#Q10", TRUE, 8, TRUE, 0);
    TEST_ParamInt64("#HFFFFFFFFFFFFFFFF", TRUE, -1, TRUE, 0);
    TEST_ParamInt64("#H10000000000000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_ParamInt64("", TRUE, 0, FALSE, SCPI_ERROR_MISSING_PARAMETER); /* missing parameter */
    TEST_ParamInt64("abcd", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR); /* Data type error */
    TEST_ParamInt64("10.5V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamInt64("10V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);

    /* test range */
    TEST_ParamInt64("2147483647", TRUE, 2147483647LL, TRUE, 0);
    TEST_ParamInt64("-2147483647", TRUE, -2147483647LL, TRUE, 0);
    TEST_ParamInt64("9223372036854775807", TRUE, 9223372036854775807LL, TRUE, 0);
    TEST_ParamInt64("-9223372036854775807", TRUE, -9223372036854775807LL, TRUE, 0);
}

#define TEST_ParamUInt64(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    uint64_t value;                                                                     \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamUInt64(&scpi_context, &value, mandatory);                        \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value, expected_value);                                         \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamUInt64(void) {
    TEST_ParamUInt64("10", TRUE, 10, TRUE, 0);
    TEST_ParamUInt64("", FALSE, 0, FALSE, 0);
    TEST_ParamUInt64("10.5", TRUE, 11, TRUE, 0);
    TEST_ParamUInt64("10.4", TRUE, 10, TRUE, 0);
    TEST_ParamUInt64("1e1", TRUE, 10, TRUE, 0);
    TEST_ParamUInt64("1 E 1", TRUE, 10, TRUE, 0);
    TEST_ParamUInt64("2.6", TRUE, 3, TRUE, 0);
    TEST_ParamUInt64("15e-1", TRUE, 2, TRUE, 0);
    TEST_ParamUInt64("0.049e2", TRUE, 5, TRUE, 0);
    TEST_ParamUInt64("4e-2", TRUE, 0, TRUE, 0);
    TEST_ParamUInt64(".5", TRUE, 1, TRUE, 0);
    TEST_ParamUInt64("18446744073709551616", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamUInt64("-1", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamUInt64("1e20", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamUInt64("#B101010", TRUE, 42, TRUE, 0);
    TEST_ParamUInt64("#H101010", TRUE, 1052688, TRUE, 0);
    TEST_ParamUInt64("#Q10", TRUE, 8, TRUE, 0);
    TEST_ParamUInt64("#Q1777777777777777777777", TRUE, UINT64_C(18446744073709551615), TRUE, 0);
    TEST_ParamUInt64("#Q2000000000000000000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_ParamUInt64("", TRUE, 0, FALSE, SCPI_ERROR_MISSING_PARAMETER); /* missing parameter */
    TEST_ParamUInt64("abcd", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR); /* Data type error */
    TEST_ParamUInt64("10.5V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamUInt64("10V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);

    /* test range */
    TEST_ParamUInt64("2147483647", TRUE, 2147483647ULL, TRUE, 0);
    TEST_ParamUInt64("4294967295", TRUE, 4294967295ULL, TRUE, 0);
    TEST_ParamUInt64("9223372036854775807", TRUE, 9223372036854775807ULL, TRUE, 0);
    TEST_ParamUInt64("18446744073709551615", TRUE, 18446744073709551615ULL, TRUE, 0);
}


#define TEST_ParamFloat(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    float value = 42;                                                                   \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamFloat(&scpi_context, &value, mandatory);                         \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_DOUBLE_EQUAL(value, expected_value, 0.000001);                        \
    } else {                                                                            \
        CU_ASSERT_DOUBLE_EQUAL(value, 42, 0);                                           \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamFloat(void) {
    TEST_ParamFloat("10", TRUE, 10, TRUE, 0);
    TEST_ParamFloat("", FALSE, 0, FALSE, 0);
    TEST_ParamFloat("10.5", TRUE, 10.5, TRUE, 0);
    TEST_ParamFloat("#B101010", TRUE, 42, TRUE, 0);
    TEST_ParamFloat("#H101010", TRUE, 1052688, TRUE, 0);
    TEST_ParamFloat("#Q10", TRUE, 8, TRUE, 0);
    TEST_ParamFloat("#HFFFFFF", TRUE, 0xFFFFFFu, TRUE, 0);
    TEST_ParamFloat("#H100000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_ParamFloat("", TRUE, 0, FALSE, SCPI_ERROR_MISSING_PARAMETER); /* missing parameter */
    TEST_ParamFloat("abcd", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR); /* Data type error */
    TEST_ParamFloat("10.5V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamFloat("10V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamFloat("9.9e37", TRUE, 9.9e37f, TRUE, 0);
#if !USE_IEEE754_NUMBERS
    TEST_ParamFloat("9.91e37", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
#endif
    TEST_ParamFloat("-1e39", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamFloat("-9.9e37", TRUE, -9.9e37f, TRUE, 0);
    TEST_ParamFloat("1e999", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamFloat("0e99999", TRUE, 0, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);
}

#define TEST_ParamDouble(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    double value = 42;                                                                  \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamDouble(&scpi_context, &value, mandatory);                        \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_DOUBLE_EQUAL(value, expected_value, 0.000001);                        \
    } else {                                                                            \
        CU_ASSERT_DOUBLE_EQUAL(value, 42, 0);                                           \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamDouble(void) {
    TEST_ParamDouble("10", TRUE, 10, TRUE, 0);
    TEST_ParamDouble("", FALSE, 0, FALSE, 0);
    TEST_ParamDouble("10.5", TRUE, 10.5, TRUE, 0);
    TEST_ParamDouble("#B101010", TRUE, 42, TRUE, 0);
    TEST_ParamDouble("#H101010", TRUE, 1052688, TRUE, 0);
    TEST_ParamDouble("#Q10", TRUE, 8, TRUE, 0);
    TEST_ParamDouble("#HFFFFFFFF", TRUE, 0xFFFFFFFFu, TRUE, 0);
    TEST_ParamDouble("#H10000000000000000", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamDouble("1 E 3", TRUE, 1000, TRUE, 0);
    TEST_ParamDouble("1\vE\f3", TRUE, 1000, TRUE, 0);
    TEST_ParamDouble("1\vE\f32001", TRUE, 0, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);

    TEST_ParamDouble("", TRUE, 0, FALSE, SCPI_ERROR_MISSING_PARAMETER); /* missing parameter */
    TEST_ParamDouble("abcd", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR); /* Data type error */
    TEST_ParamDouble("10.5V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamDouble("10V", TRUE, 0, FALSE, SCPI_ERROR_SUFFIX_NOT_ALLOWED);
    TEST_ParamDouble("-9.9e37", TRUE, -9.9e37, TRUE, 0);
#if !USE_IEEE754_NUMBERS
    TEST_ParamDouble("9.91e37", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamDouble("-1e38", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
#endif
    TEST_ParamDouble("1e999", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamDouble("9.9e37", TRUE, 9.9e37, TRUE, 0);
    TEST_ParamDouble("0e32000", TRUE, 0, TRUE, 0);
    TEST_ParamDouble("0000.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001e254", TRUE, 1, TRUE, 0);
    TEST_ParamDouble("1e-32000", TRUE, 0, TRUE, 0);
    TEST_ParamDouble("0e32001", TRUE, 0, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);
    TEST_ParamDouble("1 E -0032001", TRUE, 0, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);
    TEST_ParamDouble("1000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e-255", TRUE, 0, FALSE, SCPI_ERROR_TOO_MANY_DIGITS);
    TEST_ParamDouble("-11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111.5", TRUE, 0, FALSE, SCPI_ERROR_TOO_MANY_DIGITS);
}

#define TEST_ParamCharacters(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    const char * value;                                                                 \
    size_t value_len;                                                                   \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamCharacters(&scpi_context, &value, &value_len, mandatory);        \
    /*printf("%.*s\r\n",  (int)value_len, value);*/                                     \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_NSTRING_EQUAL(value, expected_value, value_len);                      \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamCharacters(void) {
    TEST_ParamCharacters("10", TRUE, "10", TRUE, 0);
    TEST_ParamCharacters(" ABCD", TRUE, "ABCD", TRUE, 0); /* TokProgramMnemonic */
    TEST_ParamCharacters("\"ABCD\"", TRUE, "ABCD", TRUE, 0); /* TokDoubleQuoteProgramData */
    TEST_ParamCharacters("\'ABCD\'", TRUE, "ABCD", TRUE, 0); /* TokSingleQuoteProgramData */
    TEST_ParamCharacters("#204ABCD", TRUE, "ABCD", TRUE, 0); /* TokArbitraryBlockProgramData */
}


#define TEST_ParamCopyText(data, mandatory, expected_value, expected_len, expected_result, expected_error_code) \
{                                                                                       \
    char value[100];                                                                    \
    size_t value_len;                                                                   \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamCopyText(&scpi_context, value, sizeof(value), &value_len, mandatory);\
    /*printf("%.*s\r\n",  (int)value_len, value);*/                                     \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_STRING_EQUAL(value, expected_value);                                  \
        CU_ASSERT_EQUAL(value_len, expected_len);                                       \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testSCPI_ParamCopyText(void) {
    TEST_ParamCopyText("\'abc\'", TRUE, "abc", 3, TRUE, 0);
    TEST_ParamCopyText("\"abc\"", TRUE, "abc", 3, TRUE, 0);
    TEST_ParamCopyText("\'a\'", TRUE, "a", 1, TRUE, 0);
    TEST_ParamCopyText("\'a\'\'c\'", TRUE, "a\'c", 3, TRUE, 0);
    TEST_ParamCopyText("\'a\"c\'", TRUE, "a\"c", 3, TRUE, 0);
    TEST_ParamCopyText("\"a\"\"c\"", TRUE, "a\"c", 3, TRUE, 0);
    TEST_ParamCopyText("\"a\'c\"", TRUE, "a\'c", 3, TRUE, 0);
    TEST_ParamCopyText("\"\"", TRUE, "", 0, TRUE, 0);
    TEST_ParamCopyText("", FALSE, "", 0, FALSE, 0);
    {
        char value[3];
        size_t value_len;
        scpi_error_t errCode;
        SCPI_CoreCls(&scpi_context);
        scpi_context.input_count = 0;
        paramData("\"a\"\"b\"", 6);
        CU_ASSERT_TRUE(SCPI_ParamCopyText(&scpi_context, value, sizeof(value), &value_len, TRUE));
        CU_ASSERT_EQUAL(value_len, 3);
        CU_ASSERT_EQUAL(memcmp(value, "a\"b", 3), 0);

        SCPI_CoreCls(&scpi_context);
        scpi_context.input_count = 0;
        paramData("\"abcd\"", 6);
        CU_ASSERT_FALSE(SCPI_ParamCopyText(&scpi_context, value, sizeof(value), &value_len, TRUE));
        CU_ASSERT_EQUAL(value_len, 3);
        SCPI_ErrorPop(&scpi_context, &errCode);
        CU_ASSERT_EQUAL(errCode.error_code, SCPI_ERROR_TOO_MUCH_DATA);
    }
    TEST_ParamCopyText("\"\"", FALSE, "", 0, TRUE, 0);
}

#define TEST_ParamArbitraryBlock(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    const char * value;                                                                 \
    size_t value_len;                                                                   \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamArbitraryBlock(&scpi_context, &value, &value_len, mandatory);    \
    /*printf("%.*s\r\n",  (int)value_len, value);*/                                     \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_NSTRING_EQUAL(value, expected_value, value_len);                      \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}
static void testSCPI_ParamArbitraryBlock(void) {
    TEST_ParamArbitraryBlock("#204ABCD", TRUE, "ABCD", TRUE, 0);
    TEST_ParamArbitraryBlock("\"ABCD\"", TRUE, "", FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
}

#define TEST_ParamBool(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    scpi_bool_t value;                                                                  \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamBool(&scpi_context, &value, mandatory);                          \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value, expected_value);                                         \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}
static void testSCPI_ParamBool(void) {
    TEST_ParamBool("ON", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("1", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("100", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("OFF", TRUE, FALSE, TRUE, 0);
    TEST_ParamBool("0", TRUE, FALSE, TRUE, 0);
    TEST_ParamBool("0.6", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("-0.6", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("0.4", TRUE, FALSE, TRUE, 0);
    TEST_ParamBool("0.4e1", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("4294967296", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("1e30", TRUE, TRUE, TRUE, 0);
    TEST_ParamBool("0e32001", TRUE, FALSE, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);
    TEST_ParamBool("XYZ", TRUE, FALSE, FALSE, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
}

#define TEST_ParamChoice(data, mandatory, expected_value, expected_result, expected_error_code) \
{                                                                                       \
    int32_t value;                                                                      \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamChoice(&scpi_context, test_options, &value, mandatory);          \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value, expected_value);                                         \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}
static void testSCPI_ParamChoice(void) {
    scpi_choice_def_t test_options[] = {
        {"OPTIONA", 1},
        {"OPTIONB", 2},
        {"SOURce", 3},
        SCPI_CHOICE_LIST_END /* termination of option list */
    };

    TEST_ParamChoice("ON", TRUE, 0, FALSE, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_ParamChoice("OPTIONA", TRUE, 1, TRUE, 0);
    TEST_ParamChoice("OPTIONB", TRUE, 2, TRUE, 0);
    TEST_ParamChoice("SOURCE", TRUE, 3, TRUE, 0);
    TEST_ParamChoice("SOUR", TRUE, 3, TRUE, 0);
}

#define TEST_NumericListInt(data, index, expected_range, expected_from, expected_to, expected_result, expected_error_code) \
{                                                                                       \
    scpi_bool_t result;                                                                 \
    scpi_expr_result_t result2;                                                         \
    scpi_error_t errCode;                                                               \
    scpi_parameter_t param;                                                             \
    int32_t val_from, val_to;                                                           \
    scpi_bool_t val_range;                                                              \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_Parameter(&scpi_context, &param, TRUE);                               \
    result2 = SCPI_ExprNumericListEntryInt(&scpi_context, &param, index, &val_range, &val_from, &val_to);\
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);                                 \
    CU_ASSERT_EQUAL(result2, expected_result);                                          \
    if (expected_result == SCPI_EXPR_OK) {                                              \
        CU_ASSERT_EQUAL(val_range, expected_range);                                     \
        CU_ASSERT_EQUAL(val_from, expected_from);                                       \
        if (expected_range) {                                                           \
            CU_ASSERT_EQUAL(val_to, expected_to);                                       \
        }                                                                               \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

#define TEST_NumericListDouble(data, index, expected_range, expected_from, expected_to, expected_result, expected_error_code) \
{                                                                                       \
    scpi_bool_t result;                                                                 \
    scpi_expr_result_t result2;                                                         \
    scpi_error_t errCode;                                                               \
    scpi_parameter_t param;                                                             \
    double val_from, val_to;                                                            \
    scpi_bool_t val_range;                                                              \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_Parameter(&scpi_context, &param, TRUE);                               \
    result2 = SCPI_ExprNumericListEntryDouble(&scpi_context, &param, index, &val_range, &val_from, &val_to);\
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);                                 \
    CU_ASSERT_EQUAL(result2, expected_result);                                          \
    if (expected_result == SCPI_EXPR_OK) {                                              \
        CU_ASSERT_EQUAL(val_range, expected_range);                                     \
        CU_ASSERT_DOUBLE_EQUAL(val_from, expected_from, 0.0001);                        \
        if (expected_range) {                                                           \
            CU_ASSERT_DOUBLE_EQUAL(val_to, expected_to, 0.0001);                        \
        }                                                                               \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testNumericList(void) {
    TEST_NumericListInt("(1:2,5:6)", 0, TRUE, 1, 2, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("(1:2,5:6)", 1, TRUE, 5, 6, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("(1:2,5:6)", 2, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);
    TEST_NumericListInt("(1:2,5:6)", -1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_SYSTEM_ERROR);

    TEST_NumericListInt("(12,5:6)", 0, FALSE, 12, 0, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("(12,5:6)", 1, TRUE, 5, 6, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("(12,5:6)", 2, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);

    TEST_NumericListInt("(12,5:6:3)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(12,5:6:3)", 1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(12,5:6:3)", 2, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);

    TEST_NumericListInt("(x)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(1,x)", 1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(1,)", 1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("()", 0, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);
    TEST_NumericListInt("(5000000000)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_NumericListInt("(1:5000000000)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_NumericListInt("( 1 , 2 : 5 , 7 )", 1, TRUE, 2, 5, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("( 1 , 2 : 5 , 7 )", 2, FALSE, 7, 0, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("( 1 , 2 : 5 , 7 )", 3, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);
    TEST_NumericListInt("( )", 0, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);
    TEST_NumericListInt("(1 2)", 1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(1 2)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(1,x)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(1,2,x)", 1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListInt("(1,2,3)", 2, FALSE, 3, 0, SCPI_EXPR_OK, 0);
    TEST_NumericListInt("(1,2,3)", 5, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);
    TEST_NumericListInt("()", 1, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);

    TEST_NumericListDouble("(1:2,5:6)", 0, TRUE, 1, 2, SCPI_EXPR_OK, 0);
    TEST_NumericListDouble("(1:2,5:6)", -1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_SYSTEM_ERROR);
#if !USE_IEEE754_NUMBERS
    TEST_NumericListDouble("(1:1e38)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);
#endif
    TEST_NumericListDouble("(1:2,5:6)", 1, TRUE, 5, 6, SCPI_EXPR_OK, 0);
    TEST_NumericListDouble("( -1.5e1 : 2 E 1 )", 0, TRUE, -15, 20, SCPI_EXPR_OK, 0);
    TEST_NumericListDouble("(1V:2)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListDouble("(1:2,5:6)", 2, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);

    TEST_NumericListDouble("(12,5:6)", 0, FALSE, 12, 0, SCPI_EXPR_OK, 0);
    TEST_NumericListDouble("(12,5:6)", 1, TRUE, 5, 6, SCPI_EXPR_OK, 0);
    TEST_NumericListDouble("(12,5:6)", 2, FALSE, 0, 0, SCPI_EXPR_NO_MORE, 0);

    TEST_NumericListDouble("(12,5:6:3)", 0, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListDouble("(12,5:6:3)", 1, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListDouble("(12,5:6:3)", 2, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListDouble("(12,5:)", 2, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_NumericListDouble("aaaa", 2, FALSE, 0, 0, SCPI_EXPR_ERROR, SCPI_ERROR_DATA_TYPE_ERROR);
}

#define NOPAREN(...) __VA_ARGS__

#define TEST_ChannelList(data, index, val_len, expected_range, expected_dimensions, _expected_from, _expected_to, expected_result, expected_error_code) \
{                                                                                       \
    scpi_bool_t result;                                                                 \
    scpi_expr_result_t result2;                                                         \
    scpi_error_t errCode;                                                               \
    scpi_parameter_t param;                                                             \
    int32_t val_from[val_len], val_to[val_len];                                         \
    scpi_bool_t val_range;                                                              \
    int32_t expected_from[] = {NOPAREN _expected_from};                                 \
    int32_t expected_to[] = {NOPAREN _expected_to};                                     \
    size_t val_dimensions;                                                              \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_Parameter(&scpi_context, &param, TRUE);                               \
    result2 = SCPI_ExprChannelListEntry(&scpi_context, &param, index, &val_range, val_from, val_to, val_len, &val_dimensions);\
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);                                 \
    CU_ASSERT_EQUAL(result2, expected_result);                                          \
    if (expected_result == SCPI_EXPR_OK) {                                              \
        CU_ASSERT_EQUAL(val_dimensions, expected_dimensions);                           \
        CU_ASSERT_EQUAL(val_range, expected_range);                                     \
        { size_t i; for(i = 0; (i < val_len) && (i < val_dimensions); i++) {            \
            CU_ASSERT_EQUAL(val_from[i], expected_from[i]);                             \
        }}                                                                              \
        if (expected_range) {                                                           \
            { size_t i; for(i = 0; (i < val_len) && (i < val_dimensions); i++) {        \
                CU_ASSERT_EQUAL(val_to[i], expected_to[i]);                             \
            }}                                                                          \
        }                                                                               \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testChannelList(void) {
    TEST_ChannelList("(1)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);

    TEST_ChannelList("(@1)", 0, 1, FALSE, 1, (1), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1)", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);
    TEST_ChannelList("(@1)", -1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_SYSTEM_ERROR);

    TEST_ChannelList("(@1e13 V)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@ 1 ! 2 : 3 ! 4 )", 0, 2, TRUE, 2, (1, 2), (3, 4), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2)", 0, 1, FALSE, 1, (1), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2)", 1, 1, FALSE, 1, (2), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2)", 2, 1, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);

    TEST_ChannelList("(@1,2:3)", 0, 1, FALSE, 1, (1), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2:3)", 1, 1, TRUE, 1, (2), (3), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2:3)", 2, 1, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);

    TEST_ChannelList("(@1,2!5:3!6)", 0, 2, FALSE, 1, (1), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2!5:3!6)", 1, 2, TRUE, 2, (2, 5), (3, 6), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2!5:3!6)", 2, 2, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);

    TEST_ChannelList("(@1,2!5:3!6)", 0, 1, FALSE, 1, (1), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2!5:3!6)", 1, 1, TRUE, 2, (2), (3), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2!5:3!6)", 2, 1, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);

    TEST_ChannelList("(@1,2!5:3!6!7)", 0, 2, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1,2!5:3!6!7)", 1, 2, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1,2!5:3!6!7)", 2, 2, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);

    TEST_ChannelList("(@1, 2)", 0, 1, FALSE, 1, (1), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1, 2)", 1, 1, FALSE, 1, (2), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("( @ 1 , 2 ! 5 : 3 ! 6 )", 1, 2, TRUE, 2, (2, 5), (3, 6), SCPI_EXPR_OK, 0);
    TEST_ChannelList("( @ 1 , 2 ! 5 : 3 ! 6 )", 2, 2, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);
    TEST_ChannelList("(@1 2)", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1 2)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1 x)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1,2,3!)", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1,2,3)", 2, 1, FALSE, 1, (3), (0), SCPI_EXPR_OK, 0);
    TEST_ChannelList("(@1,2,3)", 5, 1, FALSE, 0, (0), (0), SCPI_EXPR_NO_MORE, 0);
    TEST_ChannelList("(@)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@)", 2, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@5000000000)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ChannelList("(@1:2!5000000000)", 0, 2, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ChannelList("(@1,99999999999)", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ChannelList("(@1:99999999999)", 0, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_DATA_OUT_OF_RANGE);

    TEST_ChannelList("(@1,)", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("(@1,2:)", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    TEST_ChannelList("abcd", 1, 1, FALSE, 0, (0), (0), SCPI_EXPR_ERROR, SCPI_ERROR_DATA_TYPE_ERROR);
}


#define TEST_ParamNumber(data, mandatory, expected_special, expected_tag, expected_value, expected_unit, expected_base, expected_result, expected_error_code) \
{                                                                                       \
    scpi_number_t value;                                                                \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = SCPI_ParamNumber(&scpi_context, scpi_special_numbers_def, &value, mandatory);\
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(value.special, expected_special);                               \
        if (value.special) CU_ASSERT_EQUAL(value.content.tag, expected_tag);                    \
        if (!value.special) CU_ASSERT_DOUBLE_EQUAL(value.content.value, expected_value, 0.000001);\
        CU_ASSERT_EQUAL(value.unit, expected_unit);                                     \
        CU_ASSERT_EQUAL(value.base, expected_base);                                     \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testParamIsValid(void) {
    scpi_parameter_t param;
    scpi_error_t errCode;

    SCPI_CoreCls(&scpi_context);
    scpi_context.input_count = 0;
    paramData("", 0);

    CU_ASSERT_FALSE(SCPI_Parameter(&scpi_context, &param, FALSE));
    CU_ASSERT_TRUE(SCPI_ParamIsValid(&param));
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);

    CU_ASSERT_FALSE(SCPI_Parameter(&scpi_context, &param, TRUE));
    CU_ASSERT_FALSE(SCPI_ParamIsValid(&param));
    SCPI_ErrorPop(&scpi_context, &errCode);
    CU_ASSERT_EQUAL(errCode.error_code, SCPI_ERROR_MISSING_PARAMETER);
}

#define TEST_ParamNumberUnchanged(data, choices, expected_error_code) {                \
    scpi_number_t value;                                                                \
    scpi_error_t errCode;                                                               \
    value.special = TRUE;                                                               \
    value.content.tag = SCPI_NUM_DEF;                                                   \
    value.unit = SCPI_UNIT_VOLT;                                                        \
    value.base = 16;                                                                    \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    CU_ASSERT_FALSE(SCPI_ParamNumber(&scpi_context, choices, &value, TRUE));            \
    CU_ASSERT_TRUE(value.special);                                                      \
    CU_ASSERT_EQUAL(value.content.tag, SCPI_NUM_DEF);                                   \
    CU_ASSERT_EQUAL(value.unit, SCPI_UNIT_VOLT);                                        \
    CU_ASSERT_EQUAL(value.base, 16);                                                    \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
    SCPI_ErrorClear(&scpi_context);                                                     \
}

static void testParamNumber(void) {
    TEST_ParamNumberUnchanged("MAX", NULL, SCPI_ERROR_SYSTEM_ERROR);
    TEST_ParamNumberUnchanged("MAXX", scpi_special_numbers_def, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_ParamNumberUnchanged("1 XYZ", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumberUnchanged("1 EX", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumberUnchanged("1e3 zz", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumberUnchanged("1 /", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumberUnchanged("1 V/", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumberUnchanged("1 V.", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumberUnchanged("1 /V", scpi_special_numbers_def, SCPI_ERROR_INVALID_SUFFIX);
#if !USE_IEEE754_NUMBERS
    TEST_ParamNumberUnchanged("1e37 kV", scpi_special_numbers_def, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamNumberUnchanged("-1e37 kV", scpi_special_numbers_def, SCPI_ERROR_DATA_OUT_OF_RANGE);
#endif
    TEST_ParamNumberUnchanged("\"1\"", scpi_special_numbers_def, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamNumberUnchanged("", scpi_special_numbers_def, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamNumber("1", TRUE, FALSE, SCPI_NUM_NUMBER, 1, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("#Q20", TRUE, FALSE, SCPI_NUM_NUMBER, 16, SCPI_UNIT_NONE, 8, TRUE, 0);
    TEST_ParamNumber("#H20", TRUE, FALSE, SCPI_NUM_NUMBER, 32, SCPI_UNIT_NONE, 16, TRUE, 0);
    TEST_ParamNumber("#B11", TRUE, FALSE, SCPI_NUM_NUMBER, 3, SCPI_UNIT_NONE, 2, TRUE, 0);
    TEST_ParamNumber("#H10000000000000000", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 16, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamNumber("1.2", TRUE, FALSE, SCPI_NUM_NUMBER, 1.2, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("1.2e-1", TRUE, FALSE, SCPI_NUM_NUMBER, 0.12, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("1.2e-1V", TRUE, FALSE, SCPI_NUM_NUMBER, 0.12, SCPI_UNIT_VOLT, 10, TRUE, 0);
    TEST_ParamNumber("1.2mV", TRUE, FALSE, SCPI_NUM_NUMBER, 0.0012, SCPI_UNIT_VOLT, 10, TRUE, 0);
    TEST_ParamNumber("1 E 3 mV", TRUE, FALSE, SCPI_NUM_NUMBER, 1, SCPI_UNIT_VOLT, 10, TRUE, 0);
    TEST_ParamNumber("100 OHM", TRUE, FALSE, SCPI_NUM_NUMBER, 100, SCPI_UNIT_OHM, 10, TRUE, 0);
    TEST_ParamNumber("9.9e34 kV", TRUE, FALSE, SCPI_NUM_NUMBER, 9.9e37, SCPI_UNIT_VOLT, 10, TRUE, 0);
    TEST_ParamNumber("100\vOHM", TRUE, FALSE, SCPI_NUM_NUMBER, 100, SCPI_UNIT_OHM, 10, TRUE, 0);
    TEST_ParamNumber("min", TRUE, TRUE, SCPI_NUM_MIN, 0, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("infinity", TRUE, TRUE, SCPI_NUM_INF, 0, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("\"1\"", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamNumber("(1)", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamNumber("#11a", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamNumber("ninf", TRUE, TRUE, SCPI_NUM_NINF, 0, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("ninfinity", TRUE, TRUE, SCPI_NUM_NINF, 0, SCPI_UNIT_NONE, 10, TRUE, 0);
    TEST_ParamNumber("minc", TRUE, TRUE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_ParamNumber("100 xyz", TRUE, FALSE, SCPI_NUM_NUMBER, 100, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_INVALID_SUFFIX);
#if !USE_IEEE754_NUMBERS
    TEST_ParamNumber("1e38", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamNumber("1e38 V", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
#endif
    TEST_ParamNumber("1e38 mV", TRUE, FALSE, SCPI_NUM_NUMBER, 1e38 * 1e-3, SCPI_UNIT_VOLT, 10, TRUE, 0);
    TEST_ParamNumber("-1e38 mV", TRUE, FALSE, SCPI_NUM_NUMBER, -1e38 * 1e-3, SCPI_UNIT_VOLT, 10, TRUE, 0);
#if !USE_IEEE754_NUMBERS
    TEST_ParamNumber("1e41 mV", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
#endif
    TEST_ParamNumber("1e400 mV", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamNumber("0e32001 V", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_EXPONENT_TOO_LONG);
    TEST_ParamNumber("1 ABCDEFGHIJKL", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_INVALID_SUFFIX);
    TEST_ParamNumber("1 ABCDEFGHIJKLM", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_SUFFIX_TOO_LONG);
}

#define TEST_Result(func, value, expected_result) \
{\
    output_buffer_clear();\
    scpi_context.output_state = SCPI_OUTPUT_NONE;\
    size_t expected_len = strlen(expected_result);\
    size_t len = SCPI_Result##func(&scpi_context, (value));\
    CU_ASSERT_EQUAL(len, expected_len);\
    CU_ASSERT_EQUAL(output_buffer_pos, expected_len);\
    CU_ASSERT_EQUAL(memcmp(output_buffer, expected_result, expected_len), 0);\
}

#define TEST_ResultBase(func, value, base, expected_result) \
{\
    output_buffer_clear();\
    scpi_context.output_state = SCPI_OUTPUT_NONE;\
    size_t expected_len = strlen(expected_result);\
    size_t len = SCPI_Result##func##Base(&scpi_context, (value), (base));\
    CU_ASSERT_EQUAL(len, expected_len);\
    CU_ASSERT_EQUAL(output_buffer_pos, expected_len);\
    CU_ASSERT_EQUAL(memcmp(output_buffer, expected_result, expected_len), 0);\
}

static void testResultInt8(void) {
    TEST_Result(Int8, 10, "10");
    TEST_Result(Int8, -10, "-10");
    TEST_Result(Int8, 100, "100");
    TEST_Result(Int8, -100, "-100");
    TEST_Result(Int8, 256, "0");
    TEST_Result(Int8, 1111, "87");
    TEST_Result(Int8, 127, "127");
    TEST_Result(Int8, -128, "-128");
}

static void testResultUInt8(void) {
    TEST_Result(UInt8, 10, "10");
    TEST_Result(UInt8, -10, "246");
    TEST_Result(UInt8, 100, "100");
    TEST_Result(UInt8, -100, "156");
    TEST_Result(UInt8, 256, "0");
    TEST_Result(UInt8, 1111, "87");
    TEST_Result(UInt8, 127, "127");
    TEST_Result(UInt8, -128, "128");
    TEST_Result(UInt8, 0, "0");
    TEST_Result(UInt8, 255, "255");

    TEST_ResultBase(UInt8, 0xff, 16, "#HFF");
    TEST_ResultBase(UInt8, 0xff, 8, "#Q377");
    TEST_ResultBase(UInt8, 0xff, 2, "#B11111111");
}

static void testResultInt16(void) {
    TEST_Result(Int16, 10, "10");
    TEST_Result(Int16, -10, "-10");
    TEST_Result(Int16, 100, "100");
    TEST_Result(Int16, -100, "-100");
    TEST_Result(Int16, 256, "256");
    TEST_Result(Int16, 1111, "1111");
    TEST_Result(Int16, 127, "127");
    TEST_Result(Int16, -128, "-128");
    TEST_Result(Int16, 111111, "-19961");
    TEST_Result(Int16, 32767, "32767");
    TEST_Result(Int16, -32768, "-32768");
}

static void testResultUInt16(void) {
    TEST_Result(UInt16, 10, "10");
    TEST_Result(UInt16, -10, "65526");
    TEST_Result(UInt16, 100, "100");
    TEST_Result(UInt16, -100, "65436");
    TEST_Result(UInt16, 256, "256");
    TEST_Result(UInt16, 1111, "1111");
    TEST_Result(UInt16, 127, "127");
    TEST_Result(UInt16, -128, "65408");
    TEST_Result(UInt16, 111111, "45575");
    TEST_Result(UInt16, 32767, "32767");
    TEST_Result(UInt16, -32768, "32768");
    TEST_Result(UInt16, 65535, "65535");

    TEST_ResultBase(UInt16, 0xffff, 16, "#HFFFF");
    TEST_ResultBase(UInt16, 0xffff, 8, "#Q177777");
    TEST_ResultBase(UInt16, 0xffff, 2, "#B1111111111111111");
}

static void testResultInt32(void) {
    TEST_Result(Int32, 10, "10");
    TEST_Result(Int32, -10, "-10");
    TEST_Result(Int32, 2147483647L, "2147483647");
    /* TEST_Result(Int32, -2147483648L, "-2147483648"); bug in GCC */
    TEST_Result(Int32, -2147483647L, "-2147483647");
}

static void testResultUInt32(void) {
    TEST_Result(UInt32, 10, "10");
    TEST_Result(UInt32, -10, "4294967286");
    TEST_Result(UInt32, 2147483647L, "2147483647");
    /* TEST_Result(UInt32, -2147483648L, "2147483648"); bug in GCC */
    TEST_Result(UInt32, -2147483647L, "2147483649");
    TEST_Result(UInt32, 4294967295UL, "4294967295");

    TEST_ResultBase(UInt32, 0xffffffff, 16, "#HFFFFFFFF");
    TEST_ResultBase(UInt32, 0xffffffff, 8, "#Q37777777777");
    TEST_ResultBase(UInt32, 0xffffffff, 2, "#B11111111111111111111111111111111");
}

static void testResultInt64(void) {
    TEST_Result(Int64, 10, "10");
    TEST_Result(Int64, -10, "-10");
    TEST_Result(Int64, 127, "127");
    TEST_Result(Int64, -128, "-128");
    TEST_Result(Int64, 32767, "32767");
    TEST_Result(Int64, -32768, "-32768");
    TEST_Result(Int64, 2147483647L, "2147483647");
    /* TEST_Result(Int64, -2147483648, "-2147483648"); bug in gcc */
    TEST_Result(Int64, -2147483647L, "-2147483647");
    TEST_Result(Int64, 9223372036854775807LL, "9223372036854775807");
    /* TEST_Result(Int64, -9223372036854775808LL, "-9223372036854775808"); bug in GCC */
    TEST_Result(Int64, -9223372036854775807LL, "-9223372036854775807");
}

static void testResultUInt64(void) {
    TEST_Result(UInt64, 10, "10");
    TEST_Result(UInt64, -10, "18446744073709551606");
    TEST_Result(UInt64, 127, "127");
    TEST_Result(UInt64, -128, "18446744073709551488");
    TEST_Result(UInt64, 32767, "32767");
    TEST_Result(UInt64, -32768, "18446744073709518848");
    TEST_Result(UInt64, 2147483647L, "2147483647");
    /* TEST_Result(UInt64, -2147483648L, "18446744071562067968"); bug in GCC */
    TEST_Result(UInt64, -2147483647L, "18446744071562067969");
    TEST_Result(UInt64, 9223372036854775807LL, "9223372036854775807");
    /* TEST_Result(Int64, -9223372036854775808LL, "9223372036854775808"); bug in GCC */
    TEST_Result(UInt64, -9223372036854775807LL, "9223372036854775809");
    TEST_Result(UInt64, 18446744073709551615ULL, "18446744073709551615");

    TEST_ResultBase(UInt64, 0xffffffffffffffffULL, 16, "#HFFFFFFFFFFFFFFFF");
    TEST_ResultBase(UInt64, 0xffffffffffffffffULL, 8, "#Q1777777777777777777777");
    TEST_ResultBase(UInt64, 0xffffffffffffffffULL, 2, "#B1111111111111111111111111111111111111111111111111111111111111111");
}

static void testResultFloat(void) {
    TEST_Result(Float, 10, "10");
    TEST_Result(Float, -10, "-10");
    TEST_Result(Float, 127, "127");
    TEST_Result(Float, -128, "-128");
    TEST_Result(Float, 32767, "32767");
    TEST_Result(Float, -32768, "-32768");
#if !USE_IEEE754_NUMBERS
    TEST_Result(Float, 2147483647L, "2.14748E+09");
    /* TEST_Result(Float, -2147483648, "-2.14748E+09"); bug in GCC */
    TEST_Result(Float, -2147483647L, "-2.14748E+09");
    TEST_Result(Float, 9223372036854775807LL, "9.22337E+18");
    TEST_Result(Float, -9223372036854775807LL, "-9.22337E+18");

    TEST_Result(Float, 1.256e-17, "1.256E-17");
    TEST_Result(Float, -1.256e-17, "-1.256E-17");
#endif
}

static void testResultDouble(void) {
    TEST_Result(Double, 10, "10");
    TEST_Result(Double, -10, "-10");
    TEST_Result(Double, 127, "127");
    TEST_Result(Double, -128, "-128");
    TEST_Result(Double, 32767, "32767");
    TEST_Result(Double, -32768, "-32768");
    TEST_Result(Double, 2147483647, "2147483647");
    /* TEST_Result(Double, -2147483648, "-2147483648"); bug in GCC */
    TEST_Result(Double, -2147483647, "-2147483647");
    /* TEST_Result(Double, 9223372036854775807LL, "9.22337203685478E+18"); */
    /* TEST_Result(Double, -9223372036854775807LL, "-9.22337203685478E+18"); */
    TEST_Result(Double, 9223372036854700000LL, "9.2233720368547E+18");
    TEST_Result(Double, -9223372036854700000LL, "-9.2233720368547E+18");

#if !USE_IEEE754_NUMBERS
    TEST_Result(Double, 1.256e-17, "1.256E-17");
    TEST_Result(Double, -1.256e-17, "-1.256E-17");
#endif
}

#define TEST_ResultN(func, value, digits, expected_result) \
{\
    output_buffer_clear();\
    scpi_context.output_state = SCPI_OUTPUT_NONE;\
    CU_ASSERT_EQUAL(SCPI_Result##func##N(&scpi_context, (value), (digits)), strlen(expected_result));\
    CU_ASSERT_STRING_EQUAL(output_buffer, expected_result);\
}

static void testResultDigits(void) {
#if !USE_IEEE754_NUMBERS
    TEST_ResultN(Float, 1.0f / 3, 0, "0.333333");
#endif
    TEST_ResultN(Float, 1.0f / 3, 3, "0.333");
    TEST_ResultN(Float, 1.0f / 3, 9, "0.333333343");
#if !USE_IEEE754_NUMBERS
    TEST_ResultN(Float, 9.8e37f, 1, "9.8E+37");

    TEST_ResultN(Double, 1.0 / 3, 0, "0.333333333333333");
#endif
    TEST_ResultN(Double, 1.0 / 3, 8, "0.33333333");
    TEST_ResultN(Double, 12345678.9, 8, "12345679");
    TEST_ResultN(Double, 1234567890.0, 8, "1.2345679E+09");
    TEST_ResultN(Double, -1.25e-7, 3, "-1.25E-07");
    TEST_ResultN(Double, 2, 8, "2");
    TEST_ResultN(Double, 0, 8, "0");
    TEST_ResultN(Double, 9.4e37, 1, "9E+37");
#if !USE_IEEE754_NUMBERS
    TEST_ResultN(Double, 9.6e37, 1, "9.6E+37");
    TEST_ResultN(Double, -9.6e37, 1, "-9.6E+37");
    TEST_ResultN(Double, 9.89e37, 2, "9.9E+37");
    TEST_ResultN(Double, 1e300, 8, "9.9E+37");
    TEST_ResultN(Double, NAN, 1, "9.91E+37");
#endif
#if HAVE_SNPRINTF && !USE_CUSTOM_DTOSTRE
    TEST_ResultN(Double, 0.1, 17, "0.10000000000000001");
    TEST_ResultN(Double, 0.1, 255, "0.10000000000000001");
#else
    TEST_ResultN(Double, 1.0 / 3, 17, "0.333333333333333");
    TEST_ResultN(Double, 1.0 / 3, 255, "0.333333333333333");
#endif
}

static void testResultBool(void) {
    TEST_Result(Bool, TRUE, "1");
    TEST_Result(Bool, FALSE, "0");
    TEST_Result(Bool, 1000, "1");
}

static void testResultMnemonic(void) {
    TEST_Result(Mnemonic, "a", "a");
    TEST_Result(Mnemonic, "abcd", "abcd");
    TEST_Result(Mnemonic, "abcd123", "abcd123");

    output_buffer_clear();
    scpi_context.output_state = SCPI_OUTPUT_NONE;
    CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, scpi_special_numbers_def, SCPI_NUM_MIN), 3);
    CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, scpi_special_numbers_def, SCPI_NUM_INF), 4);
    CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, scpi_special_numbers_def, -12345), 0);
    CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, NULL, SCPI_NUM_MIN), 0);
    CU_ASSERT_EQUAL(scpi_context.output_state, SCPI_OUTPUT_UNIT);
    CU_ASSERT_EQUAL(output_buffer_pos, 7);
    CU_ASSERT_EQUAL(memcmp(output_buffer, "MIN,INF", 7), 0);

    {
        const scpi_choice_def_t choices[] = {
            {"CHANnel1", 1},
            {"ON", 2},
            {"auto", 3},
            SCPI_CHOICE_LIST_END
        };
        output_buffer_clear();
        scpi_context.output_state = SCPI_OUTPUT_NONE;
        CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, choices, 1), 4);
        CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, choices, 2), 3);
        CU_ASSERT_EQUAL(SCPI_ResultChoice(&scpi_context, choices, 3), 5);
        CU_ASSERT_EQUAL(output_buffer_pos, 12);
        CU_ASSERT_EQUAL(memcmp(output_buffer, "CHAN,ON,AUTO", 12), 0);
    }
}

static void testResultText(void) {
    TEST_Result(Text, "a", "\"a\"");
    TEST_Result(Text, "abcd", "\"abcd\"");
    TEST_Result(Text, "abcd123", "\"abcd123\"");
    TEST_Result(Text, "abcd\"123", "\"abcd\"\"123\"");
    TEST_Result(Text, "abcd\"", "\"abcd\"\"\"");
}

static void testResultArbitraryBlock(void) {
#define SCPI_ResultArbitraryBlockString(c, s) SCPI_ResultArbitraryBlock((c), (s), strlen(s))

    TEST_Result(ArbitraryBlockString, "a", "#11a");
    TEST_Result(ArbitraryBlockString, "a\"", "#12a\"");
    TEST_Result(ArbitraryBlockString, "a\r\n", "#13a\r\n");
    TEST_Result(ArbitraryBlockString, "X1234567890", "#211X1234567890");
    TEST_Result(ArbitraryBlockString, "X1234567890\x80x", "#213X1234567890\x80x");

    output_buffer_clear();
    scpi_context.output_state = SCPI_OUTPUT_NONE;
    SCPI_ResultArbitraryBlockHeader(&scpi_context, 0);
    SCPI_ResultInt32(&scpi_context, 1);
    SCPI_ResultArbitraryBlock(&scpi_context, "", 0);
    SCPI_ResultInt32(&scpi_context, 2);
    CU_ASSERT_EQUAL(output_buffer_pos, 11);
    CU_ASSERT_EQUAL(memcmp(output_buffer, "#10,1,#10,2", 11), 0);

    TEST_Result(ArbitraryBlockHeader, 999999999, "#9999999999");
    scpi_context.arbitrary_remaining = 0;
    TEST_Result(ArbitraryBlockHeader, 1000000000, "");
    CU_ASSERT_EQUAL(scpi_context.arbitrary_remaining, 0);
}

static void testResultArray(void) {

#define SCPI_ResultArrayInt8ASCII(c, a) SCPI_ResultArrayInt8((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayUInt8ASCII(c, a) SCPI_ResultArrayUInt8((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayInt16ASCII(c, a) SCPI_ResultArrayInt16((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayUInt16ASCII(c, a) SCPI_ResultArrayUInt16((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayInt32ASCII(c, a) SCPI_ResultArrayInt32((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayUInt32ASCII(c, a) SCPI_ResultArrayUInt32((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayInt64ASCII(c, a) SCPI_ResultArrayInt64((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayUInt64ASCII(c, a) SCPI_ResultArrayUInt64((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayFloatASCII(c, a) SCPI_ResultArrayFloat((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)
#define SCPI_ResultArrayDoubleASCII(c, a) SCPI_ResultArrayDouble((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_ASCII)

#define SCPI_ResultArrayInt8NORMAL(c, a) SCPI_ResultArrayInt8((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayUInt8NORMAL(c, a) SCPI_ResultArrayUInt8((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayInt16NORMAL(c, a) SCPI_ResultArrayInt16((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayUInt16NORMAL(c, a) SCPI_ResultArrayUInt16((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayInt32NORMAL(c, a) SCPI_ResultArrayInt32((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayUInt32NORMAL(c, a) SCPI_ResultArrayUInt32((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayInt64NORMAL(c, a) SCPI_ResultArrayInt64((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayUInt64NORMAL(c, a) SCPI_ResultArrayUInt64((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayFloatNORMAL(c, a) SCPI_ResultArrayFloat((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)
#define SCPI_ResultArrayDoubleNORMAL(c, a) SCPI_ResultArrayDouble((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_NORMAL)

#define SCPI_ResultArrayInt8SWAPPED(c, a) SCPI_ResultArrayInt8((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayUInt8SWAPPED(c, a) SCPI_ResultArrayUInt8((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayInt16SWAPPED(c, a) SCPI_ResultArrayInt16((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayUInt16SWAPPED(c, a) SCPI_ResultArrayUInt16((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayInt32SWAPPED(c, a) SCPI_ResultArrayInt32((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayUInt32SWAPPED(c, a) SCPI_ResultArrayUInt32((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayInt64SWAPPED(c, a) SCPI_ResultArrayInt64((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayUInt64SWAPPED(c, a) SCPI_ResultArrayUInt64((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayFloatSWAPPED(c, a) SCPI_ResultArrayFloat((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)
#define SCPI_ResultArrayDoubleSWAPPED(c, a) SCPI_ResultArrayDouble((c), (a), sizeof(a)/sizeof(*a), SCPI_FORMAT_SWAPPED)

    int8_t int8_arr[] = {-5, 48, 49, 109, 87};
    TEST_Result(ArrayInt8ASCII, int8_arr, "-5,48,49,109,87");
    TEST_Result(ArrayInt8NORMAL, int8_arr, "#15" "\xFB" "01mW");
    TEST_Result(ArrayInt8SWAPPED, int8_arr, "#15" "\xFB" "01mW");

    uint8_t uint8_arr[] = {250, 48, 49, 109, 87};
    TEST_Result(ArrayUInt8ASCII, uint8_arr, "250,48,49,109,87");
    TEST_Result(ArrayUInt8NORMAL, uint8_arr, "#15" "\xFA" "01mW");
    TEST_Result(ArrayUInt8SWAPPED, uint8_arr, "#15" "\xFA" "01mW");

    int16_t int16_arr[] = {-5, 18505, 12340};
    TEST_Result(ArrayInt16ASCII, int16_arr, "-5,18505,12340");
    TEST_Result(ArrayInt16NORMAL, int16_arr, "#16" "\xFF\xFB" "HI" "04");
    TEST_Result(ArrayInt16SWAPPED, int16_arr, "#16" "\xFB\xFF" "IH" "40");

    uint16_t uint16_arr[] = {65531, 18505, 12340};
    TEST_Result(ArrayUInt16ASCII, uint16_arr, "65531,18505,12340");
    TEST_Result(ArrayUInt16NORMAL, uint16_arr, "#16" "\xFF\xFB" "HI" "04");
    TEST_Result(ArrayUInt16SWAPPED, uint16_arr, "#16" "\xFB\xFF" "IH" "40");

    int32_t int32_arr[] = {-5L, 808530483L, 1094861636L};
    TEST_Result(ArrayInt32ASCII, int32_arr, "-5,808530483,1094861636");
    TEST_Result(ArrayInt32NORMAL, int32_arr, "#212" "\xFF\xFF\xFF\xFB" "0123" "ABCD");
    TEST_Result(ArrayInt32SWAPPED, int32_arr, "#212" "\xFB\xFF\xFF\xFF" "3210" "DCBA");

    uint32_t uint32_arr[] = {4294967291UL, 808530483UL, 1094861636UL};
    TEST_Result(ArrayUInt32ASCII, uint32_arr, "4294967291,808530483,1094861636");
    TEST_Result(ArrayUInt32NORMAL, uint32_arr, "#212" "\xFF\xFF\xFF\xFB" "0123" "ABCD");
    TEST_Result(ArrayUInt32SWAPPED, uint32_arr, "#212" "\xFB\xFF\xFF\xFF" "3210" "DCBA");

    int64_t int64_arr[] = {-5LL, 3472611983179986487LL};
    TEST_Result(ArrayInt64ASCII, int64_arr, "-5,3472611983179986487");
    TEST_Result(ArrayInt64NORMAL, int64_arr, "#216" "\xFF\xFF\xFF\xFF" "\xFF\xFF\xFF\xFB" "01234567");
    TEST_Result(ArrayInt64SWAPPED, int64_arr, "#216" "\xFB\xFF\xFF\xFF" "\xFF\xFF\xFF\xFF" "76543210");

    uint64_t uint64_arr[] = {18446744073709551611ULL, 3472611983179986487ULL};
    TEST_Result(ArrayUInt64ASCII, uint64_arr, "18446744073709551611,3472611983179986487");
    TEST_Result(ArrayUInt64NORMAL, uint64_arr, "#216" "\xFF\xFF\xFF\xFF" "\xFF\xFF\xFF\xFB" "01234567");
    TEST_Result(ArrayUInt64SWAPPED, uint64_arr, "#216" "\xFB\xFF\xFF\xFF" "\xFF\xFF\xFF\xFF" "76543210");

    float float_arr[] = {0.7549173, 3.0196693};
#if !USE_IEEE754_NUMBERS
    TEST_Result(ArrayFloatASCII, float_arr, "0.754917,3.01967");
#endif
    TEST_Result(ArrayFloatNORMAL, float_arr, "#18" "?ABC" "@ABC");
    TEST_Result(ArrayFloatSWAPPED, float_arr, "#18" "CBA?" "CBA@");

    double double_arr[] = {76543217654321, 1234567891234567};
#if !USE_IEEE754_NUMBERS
    TEST_Result(ArrayDoubleASCII, double_arr, "76543217654321,1.23456789123457E+15");
#endif
    TEST_Result(ArrayDoubleNORMAL, double_arr, "#216" "\x42\xd1\x67\x66\xd3\x16\x8c\x40" "\x43\x11\x8b\x54\xf2\x6e\xbc\x1c");
    TEST_Result(ArrayDoubleSWAPPED, double_arr, "#216" "\x40\x8c\x16\xd3\x66\x67\xd1\x42" "\x1c\xbc\x6e\xf2\x54\x8b\x11\x43");
}

#define _countof(a) (sizeof(a)/sizeof(*(a)))

#define TEST_ParamArrayDouble(T, func, data, mandatory, _expected_value, expected_result, expected_error_code) \
{                                                                                       \
    T value[10];                                                                        \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
    T expected_value[] = {NOPAREN _expected_value};                                     \
    size_t o_count;                                                                     \
    size_t i_count = _countof(expected_value);                                          \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = func(&scpi_context, value, 10, &o_count, SCPI_FORMAT_ASCII, mandatory);    \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(i_count, o_count);                                              \
        size_t i;                                                                       \
        for(i = 0; i < o_count; i++) {                                                  \
            CU_ASSERT_DOUBLE_EQUAL(value[i], expected_value[i], 0.000001);              \
        }                                                                               \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

#define TEST_ParamArrayInt(T, func, data, mandatory, _expected_value, expected_result, expected_error_code) \
{                                                                                       \
    T value[10];                                                                        \
    scpi_bool_t result;                                                                 \
    scpi_error_t errCode;                                                               \
    T expected_value[] = {NOPAREN _expected_value};                                     \
    size_t o_count;                                                                     \
    size_t i_count = _countof(expected_value);                                          \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    result = func(&scpi_context, value, 10, &o_count, SCPI_FORMAT_ASCII, mandatory);    \
                                                                                        \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(result, expected_result);                                           \
    if (expected_result) {                                                              \
        CU_ASSERT_EQUAL(i_count, o_count);                                              \
        size_t i;                                                                       \
        for(i = 0; i < o_count; i++) {                                                  \
            CU_ASSERT_EQUAL(value[i], expected_value[i]);                               \
        }                                                                               \
    }                                                                                   \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
}

static void testParamArrayError(void) {
    double value[3];
    scpi_error_t errCode;
    size_t o_count;

#define TEST_PARAM_ARRAY_ERROR(data, mandatory, result, count, error) do {              \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, strlen(data));                                                      \
    CU_ASSERT_EQUAL(SCPI_ParamArrayDouble(&scpi_context, value, 3, &o_count, SCPI_FORMAT_ASCII, mandatory), result); \
    CU_ASSERT_EQUAL(o_count, count);                                                    \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(errCode.error_code, error);                                         \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);                                 \
} while(0)

    TEST_PARAM_ARRAY_ERROR("1,ABC,3", TRUE, FALSE, 1, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_PARAM_ARRAY_ERROR("1,2,1e999", FALSE, FALSE, 2, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_PARAM_ARRAY_ERROR("ABC", FALSE, FALSE, 0, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_PARAM_ARRAY_ERROR("ABC", TRUE, FALSE, 0, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_PARAM_ARRAY_ERROR("", FALSE, TRUE, 0, 0);
    TEST_PARAM_ARRAY_ERROR("1,2", FALSE, TRUE, 2, 0);

    /* an older error of the command does not matter */
    scpi_context.input_count = 0;
    paramData("1,2", 3);
    SCPI_ErrorPush(&scpi_context, SCPI_ERROR_EXECUTION_ERROR);
    CU_ASSERT_TRUE(SCPI_ParamArrayDouble(&scpi_context, value, 3, &o_count, SCPI_FORMAT_ASCII, TRUE));
    CU_ASSERT_EQUAL(o_count, 2);
    SCPI_CoreCls(&scpi_context);
}

static void testParamArray(void) {
    TEST_ParamArrayDouble(double, SCPI_ParamArrayDouble, "1, 2, 3", TRUE, (1, 2, 3), TRUE, SCPI_ERROR_NO_ERROR);
    TEST_ParamArrayDouble(double, SCPI_ParamArrayDouble, "", TRUE, (0), FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamArrayDouble(double, SCPI_ParamArrayDouble, "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11", TRUE, (1, 2, 3, 4, 5, 6, 7, 8, 9, 10), TRUE, SCPI_ERROR_NO_ERROR);

    TEST_ParamArrayDouble(float, SCPI_ParamArrayFloat, "1, 2, 3", TRUE, (1, 2, 3), TRUE, SCPI_ERROR_NO_ERROR);
    TEST_ParamArrayDouble(float, SCPI_ParamArrayFloat, "", TRUE, (0), FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamArrayDouble(float, SCPI_ParamArrayFloat, "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11", TRUE, (1, 2, 3, 4, 5, 6, 7, 8, 9, 10), TRUE, SCPI_ERROR_NO_ERROR);

    TEST_ParamArrayInt(int32_t, SCPI_ParamArrayInt32, "1, 2, 3", TRUE, (1, 2, 3), TRUE, SCPI_ERROR_NO_ERROR);
    TEST_ParamArrayInt(int32_t, SCPI_ParamArrayInt32, "", TRUE, (0), FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamArrayInt(int32_t, SCPI_ParamArrayInt32, "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11", TRUE, (1, 2, 3, 4, 5, 6, 7, 8, 9, 10), TRUE, SCPI_ERROR_NO_ERROR);

    TEST_ParamArrayInt(uint32_t, SCPI_ParamArrayUInt32, "1, 2, 3", TRUE, (1, 2, 3), TRUE, SCPI_ERROR_NO_ERROR);
    TEST_ParamArrayInt(uint32_t, SCPI_ParamArrayUInt32, "", TRUE, (0), FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamArrayInt(uint32_t, SCPI_ParamArrayUInt32, "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11", TRUE, (1, 2, 3, 4, 5, 6, 7, 8, 9, 10), TRUE, SCPI_ERROR_NO_ERROR);

    TEST_ParamArrayInt(int64_t, SCPI_ParamArrayInt64, "1, 2, 3", TRUE, (1, 2, 3), TRUE, SCPI_ERROR_NO_ERROR);
    TEST_ParamArrayInt(int64_t, SCPI_ParamArrayInt64, "", TRUE, (0), FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamArrayInt(int64_t, SCPI_ParamArrayInt64, "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11", TRUE, (1, 2, 3, 4, 5, 6, 7, 8, 9, 10), TRUE, SCPI_ERROR_NO_ERROR);

    TEST_ParamArrayInt(uint64_t, SCPI_ParamArrayUInt64, "1, 2, 3", TRUE, (1, 2, 3), TRUE, SCPI_ERROR_NO_ERROR);
    TEST_ParamArrayInt(uint64_t, SCPI_ParamArrayUInt64, "", TRUE, (0), FALSE, SCPI_ERROR_MISSING_PARAMETER);
    TEST_ParamArrayInt(uint64_t, SCPI_ParamArrayUInt64, "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11", TRUE, (1, 2, 3, 4, 5, 6, 7, 8, 9, 10), TRUE, SCPI_ERROR_NO_ERROR);
}

#define TEST_ParamArrayBlock(T, func, data, format, _expected_value, expected_error_code) \
{                                                                                       \
    T value[3];                                                                         \
    T expected_value[] = {NOPAREN _expected_value};                                     \
    scpi_error_t errCode;                                                               \
    size_t o_count = 99;                                                                \
    size_t i;                                                                           \
                                                                                        \
    SCPI_CoreCls(&scpi_context);                                                        \
    scpi_context.input_count = 0;                                                       \
    paramData(data, sizeof(data) - 1);                                                  \
    CU_ASSERT_EQUAL(func(&scpi_context, value, 3, &o_count, format, TRUE), expected_error_code == 0); \
    SCPI_ErrorPop(&scpi_context, &errCode);                                             \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error_code);                           \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);                                 \
    CU_ASSERT_EQUAL(o_count, expected_error_code ? 0 : _countof(expected_value));       \
    for (i = 0; (i < o_count) && (i < 3); i++) {                                        \
        CU_ASSERT_EQUAL(value[i], expected_value[i]);                                   \
    }                                                                                   \
}

static void testParamArrayBlock(void) {
    int32_t value[3];
    size_t o_count;

    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "#18" "\xFF\xFF\xFF\xFB" "0123", SCPI_FORMAT_NORMAL, (-5, 808530483), 0);
    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "#18" "\xFB\xFF\xFF\xFF" "3210", SCPI_FORMAT_SWAPPED, (-5, 808530483), 0);
    TEST_ParamArrayBlock(uint32_t, SCPI_ParamArrayUInt32, "#14" "\xFF\xFF\xFF\xFB", SCPI_FORMAT_NORMAL, (4294967291UL), 0);
    TEST_ParamArrayBlock(uint32_t, SCPI_ParamArrayUInt32, "#14" "\xFB\xFF\xFF\xFF", SCPI_FORMAT_SWAPPED, (4294967291UL), 0);
    TEST_ParamArrayBlock(int64_t, SCPI_ParamArrayInt64, "#216" "\xFF\xFF\xFF\xFF" "\xFF\xFF\xFF\xFB" "01234567", SCPI_FORMAT_NORMAL, (-5, 3472611983179986487LL), 0);
    TEST_ParamArrayBlock(int64_t, SCPI_ParamArrayInt64, "#216" "\xFB\xFF\xFF\xFF" "\xFF\xFF\xFF\xFF" "76543210", SCPI_FORMAT_SWAPPED, (-5, 3472611983179986487LL), 0);
    TEST_ParamArrayBlock(uint64_t, SCPI_ParamArrayUInt64, "#18" "01234567", SCPI_FORMAT_NORMAL, (3472611983179986487ULL), 0);
    TEST_ParamArrayBlock(uint64_t, SCPI_ParamArrayUInt64, "#18" "76543210", SCPI_FORMAT_SWAPPED, (3472611983179986487ULL), 0);
    TEST_ParamArrayBlock(float, SCPI_ParamArrayFloat, "#212" "?ABC" "@ABC" "\xC0\x00\x00\x00", SCPI_FORMAT_NORMAL, (0.7549173f, 3.0196693f, -2), 0);
    TEST_ParamArrayBlock(float, SCPI_ParamArrayFloat, "#18" "CBA?" "CBA@", SCPI_FORMAT_SWAPPED, (0.7549173f, 3.0196693f), 0);
    TEST_ParamArrayBlock(double, SCPI_ParamArrayDouble, "#18" "\x42\xd1\x67\x66\xd3\x16\x8c\x40", SCPI_FORMAT_NORMAL, (76543217654321), 0);
    TEST_ParamArrayBlock(double, SCPI_ParamArrayDouble, "#18" "\x40\x8c\x16\xd3\x66\x67\xd1\x42", SCPI_FORMAT_SWAPPED, (76543217654321), 0);

    /* list of values in binary format */
    TEST_ParamArrayBlock(double, SCPI_ParamArrayDouble, "1.5, -2", SCPI_FORMAT_NORMAL, (1.5, -2), 0);
    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "1, #HFF", SCPI_FORMAT_SWAPPED, (1, 255), 0);

    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "#15" "01234", SCPI_FORMAT_NORMAL, (0), SCPI_ERROR_INVALID_BLOCK_DATA);
    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "#216" "0123456789012345", SCPI_FORMAT_NORMAL, (0), SCPI_ERROR_TOO_MUCH_DATA);
    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "#14" "0123", SCPI_FORMAT_ASCII, (0), SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "\"0123\"", SCPI_FORMAT_NORMAL, (0), SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamArrayBlock(int32_t, SCPI_ParamArrayInt32, "", SCPI_FORMAT_NORMAL, (0), SCPI_ERROR_MISSING_PARAMETER);

    /* empty block */
    SCPI_CoreCls(&scpi_context);
    scpi_context.input_count = 0;
    paramData("#10", 3);
    CU_ASSERT_TRUE(SCPI_ParamArrayInt32(&scpi_context, value, 3, &o_count, SCPI_FORMAT_NORMAL, TRUE));
    CU_ASSERT_EQUAL(o_count, 0);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);

    /* parameter after the block is not consumed */
    scpi_context.input_count = 0;
    paramData("#14" "0123" ",7", 9);
    CU_ASSERT_TRUE(SCPI_ParamArrayInt32(&scpi_context, value, 3, &o_count, SCPI_FORMAT_NORMAL, TRUE));
    CU_ASSERT_EQUAL(o_count, 1);
    CU_ASSERT_EQUAL(value[0], 808530483);
    CU_ASSERT_TRUE(SCPI_ParamInt32(&scpi_context, value, TRUE));
    CU_ASSERT_EQUAL(value[0], 7);
}

#define TEST_FORMAT(cmd, output, expected_error) do {           \
    scpi_error_t errCode;                                       \
    SCPI_CoreCls(&scpi_context);                                \
    output_buffer_clear();                                      \
    SCPI_Input(&scpi_context, cmd "\n", strlen(cmd) + 1);       \
    CU_ASSERT_STRING_EQUAL(output_buffer, output);              \
    SCPI_ErrorPop(&scpi_context, &errCode);                     \
    CU_ASSERT_EQUAL(errCode.error_code, expected_error);        \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);         \
} while(0)

static void testFormatCommands(void) {
    scpi_context.output_state = SCPI_OUTPUT_NONE;
    TEST_FORMAT("*RST;:FORM?;FORM:BORD?", "ASC,0;NORM" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM REAL;FORM?", "REAL,64" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM:DATA REAL,32;DATA?", "REAL,32" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM INTEGER;FORM?", "INT,16" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM UINT;FORM?", "UINT,16" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM UINT,64;FORM?", "UINT,64" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM INT,8;FORM?", "INT,8" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM HEX;FORM?", "HEX,0" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM OCT,22;FORM?", "OCT,22" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM BIN,64;FORM?", "BIN,64" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM ASC,7.6;FORM?", "ASC,8" SCPI_LINE_ENDING, 0);
    TEST_FORMAT("FORM:BORD SWAP;BORD?", "SWAP" SCPI_LINE_ENDING, 0);

    /* the state is not changed by an error */
    TEST_FORMAT("FORM", "", SCPI_ERROR_MISSING_PARAMETER);
    TEST_FORMAT("FORM PACK", "", SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_FORMAT("FORM 1", "", SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_FORMAT("FORM REAL,16", "", SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_FORMAT("FORM INT,64", "", SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_FORMAT("FORM UINT,12", "", SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_FORMAT("FORM ASC,-1", "", SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_FORMAT("FORM ASC,18", "", SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_FORMAT("FORM HEX,17", "", SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_FORMAT("FORM OCT,23", "", SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_FORMAT("FORM BIN,65", "", SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_FORMAT("FORM REAL,ABC", "", SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_FORMAT("FORM:BORD ABC", "", SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
    TEST_FORMAT("FORM?;FORM:BORD?", "ASC,8;SWAP" SCPI_LINE_ENDING, 0);

    TEST_FORMAT("*RST;:FORM?;FORM:BORD?", "ASC,0;NORM" SCPI_LINE_ENDING, 0);
}

#define TEST_RESULT_SELECTED(format, func, array, expected) do {                       \
    SCPI_Input(&scpi_context, "*RST;:FORM " format "\n", strlen(format) + 12);          \
    output_buffer_clear();                                                              \
    scpi_context.output_state = SCPI_OUTPUT_NONE;                                       \
    CU_ASSERT_EQUAL(func(&scpi_context, array, _countof(array), SCPI_FORMAT_SELECTED), sizeof (expected) - 1); \
    CU_ASSERT_EQUAL(output_buffer_pos, sizeof (expected) - 1);                          \
    CU_ASSERT_EQUAL(memcmp(output_buffer, expected, sizeof (expected) - 1), 0);         \
    CU_ASSERT_EQUAL(scpi_context.arbitrary_remaining, 0);                               \
} while(0)

static void testResultArraySelected(void) {
    const int8_t i8[] = {-1, 5};
    const uint8_t u8[] = {255};
    const int16_t i16[] = {-300, 7};
    const uint16_t u16[] = {65535};
    const int32_t i32[] = {-40000, 7, 40000};
    const uint32_t u32[] = {4294967295UL};
    const int64_t i64[] = {-5, 0x7FFFFFFFFFFFFFFFLL};
    const uint64_t u64[] = {18446744073709551615ULL};
    /* rounded twice if converted to float through double */
    const int64_t i64_tie[] = {1152921573326323713LL};
    const uint64_t u64_tie[] = {9223372586610589697ULL};
    const float f[] = {1.5f, -2};
    const double d[] = {1.0 / 3, -2.5, 1e300};
    const double special[] = {NAN, INFINITY, -INFINITY};

    SCPI_CoreCls(&scpi_context);

    TEST_RESULT_SELECTED("ASC", SCPI_ResultArrayInt8, i8, "-1,5");
    TEST_RESULT_SELECTED("ASC,1", SCPI_ResultArrayInt32, i32, "-40000,7,40000");
    TEST_RESULT_SELECTED("ASC", SCPI_ResultArrayInt64, i64, "-5,9223372036854775807");
    TEST_RESULT_SELECTED("ASC", SCPI_ResultArrayUInt64, u64, "18446744073709551615");
    TEST_RESULT_SELECTED("ASC,4", SCPI_ResultArrayFloat, f, "1.5,-2");
#if !USE_IEEE754_NUMBERS
    TEST_RESULT_SELECTED("ASC", SCPI_ResultArrayDouble, d, "0.333333333333333,-2.5,9.9E+37");
    TEST_RESULT_SELECTED("ASC,4", SCPI_ResultArrayDouble, d, "0.3333,-2.5,9.9E+37");
#endif

    TEST_RESULT_SELECTED("REAL,32", SCPI_ResultArrayFloat, f, "#18" "\x3F\xC0\x00\x00" "\xC0\x00\x00\x00");
    TEST_RESULT_SELECTED("REAL,32;FORM:BORD SWAP", SCPI_ResultArrayFloat, f, "#18" "\x00\x00\xC0\x3F" "\x00\x00\x00\xC0");
    TEST_RESULT_SELECTED("REAL", SCPI_ResultArrayFloat, f, "#216" "\x3F\xF8\0\0\0\0\0\0" "\xC0\0\0\0\0\0\0\0");
    TEST_RESULT_SELECTED("REAL;FORM:BORD SWAP", SCPI_ResultArrayFloat, f, "#216" "\0\0\0\0\0\0\xF8\x3F" "\0\0\0\0\0\0\0\xC0");
    TEST_RESULT_SELECTED("REAL,32", SCPI_ResultArrayDouble, d, "#212" "\x3E\xAA\xAA\xAB" "\xC0\x20\x00\x00" "\x7F\x80\x00\x00");
    TEST_RESULT_SELECTED("REAL,32", SCPI_ResultArrayInt16, i16, "#18" "\xC3\x96\x00\x00" "\x40\xE0\x00\x00");
    TEST_RESULT_SELECTED("REAL,32", SCPI_ResultArrayInt64, i64_tie, "#14" "\x5D\x80\x00\x01");
    TEST_RESULT_SELECTED("REAL,32", SCPI_ResultArrayUInt64, u64_tie, "#14" "\x5F\x00\x00\x01");
    TEST_RESULT_SELECTED("REAL", SCPI_ResultArrayUInt64, u64, "#18" "\x43\xF0\0\0\0\0\0\0");

    TEST_RESULT_SELECTED("INT", SCPI_ResultArrayInt32, i32, "#16" "\x80\x00" "\x00\x07" "\x7F\xFF");
    TEST_RESULT_SELECTED("INT;FORM:BORD SWAP", SCPI_ResultArrayInt32, i32, "#16" "\x00\x80" "\x07\x00" "\xFF\x7F");
    TEST_RESULT_SELECTED("INT", SCPI_ResultArrayInt16, i16, "#14" "\xFE\xD4" "\x00\x07");
    TEST_RESULT_SELECTED("INT,8", SCPI_ResultArrayUInt8, u8, "#11" "\x7F");
    TEST_RESULT_SELECTED("INT,32", SCPI_ResultArrayInt8, i8, "#18" "\xFF\xFF\xFF\xFF" "\x00\x00\x00\x05");
    TEST_RESULT_SELECTED("INT", SCPI_ResultArrayDouble, d, "#16" "\x00\x00" "\xFF\xFD" "\x7F\xFF");
    TEST_RESULT_SELECTED("INT", SCPI_ResultArrayDouble, special, "#16" "\x7F\xFF" "\x7F\xFF" "\x80\x00");
    TEST_RESULT_SELECTED("UINT", SCPI_ResultArrayInt16, i16, "#14" "\x00\x00" "\x00\x07");
    TEST_RESULT_SELECTED("UINT,32", SCPI_ResultArrayUInt16, u16, "#14" "\x00\x00\xFF\xFF");
    TEST_RESULT_SELECTED("UINT,64", SCPI_ResultArrayDouble, d, "#224" "\0\0\0\0\0\0\0\0" "\0\0\0\0\0\0\0\0" "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF");

    TEST_RESULT_SELECTED("HEX", SCPI_ResultArrayInt8, i8, "#HFF,#H5");
    TEST_RESULT_SELECTED("HEX,4", SCPI_ResultArrayInt8, i8, "#H00FF,#H0005");
    TEST_RESULT_SELECTED("HEX,1", SCPI_ResultArrayUInt32, u32, "#HFFFFFFFF");
    TEST_RESULT_SELECTED("HEX", SCPI_ResultArrayFloat, f, "#H2,#HFFFFFFFFFFFFFFFE");
    TEST_RESULT_SELECTED("OCT,4", SCPI_ResultArrayUInt8, u8, "#Q0377");
    TEST_RESULT_SELECTED("BIN,4", SCPI_ResultArrayInt8, i8, "#B11111111,#B0101");
    TEST_RESULT_SELECTED("BIN,64", SCPI_ResultArrayUInt8, u8, "#B0000000000000000000000000000000000000000000000000000000011111111");

    SCPI_CoreRst(&scpi_context);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);
}

#define TEST_PARAM_SELECTED(format, T, func, data, expected_value, expected_error_code) do { \
    SCPI_Input(&scpi_context, "*RST;:FORM " format "\n", strlen(format) + 12);          \
    TEST_ParamArrayBlock(T, func, data, SCPI_FORMAT_SELECTED, expected_value, expected_error_code); \
} while(0)

static void testParamArraySelected(void) {
    TEST_PARAM_SELECTED("ASC", double, SCPI_ParamArrayDouble, "1.5,2", (1.5, 2), 0);
    TEST_PARAM_SELECTED("ASC", double, SCPI_ParamArrayDouble, "#18" "01234567", (0), SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_PARAM_SELECTED("HEX", double, SCPI_ParamArrayDouble, "#18" "01234567", (0), SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_PARAM_SELECTED("REAL", double, SCPI_ParamArrayDouble, "1.5,#H10", (1.5, 16), 0);
    TEST_PARAM_SELECTED("REAL", double, SCPI_ParamArrayDouble, "#18" "\x3F\xF8\0\0\0\0\0\0", (1.5), 0);
    TEST_PARAM_SELECTED("REAL;FORM:BORD SWAP", double, SCPI_ParamArrayDouble, "#18" "\0\0\0\0\0\0\xF8\x3F", (1.5), 0);
    TEST_PARAM_SELECTED("REAL,32", double, SCPI_ParamArrayDouble, "#18" "\x3F\xC0\0\0" "\xC0\0\0\0", (1.5, -2), 0);
    TEST_PARAM_SELECTED("REAL,32", int32_t, SCPI_ParamArrayInt32, "#18" "\x3F\xC0\0\0" "\xC0\0\0\0", (2, -2), 0);
    TEST_PARAM_SELECTED("REAL,32", uint32_t, SCPI_ParamArrayUInt32, "#18" "\x3F\xC0\0\0" "\xC0\0\0\0", (0), SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_PARAM_SELECTED("REAL,32", int32_t, SCPI_ParamArrayInt32, "#14" "\x7F\xC0\0\0", (0), SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_PARAM_SELECTED("REAL", float, SCPI_ParamArrayFloat, "#18" "\x7E\x37\0\0\0\0\0\0", (0), SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_PARAM_SELECTED("REAL", float, SCPI_ParamArrayFloat, "#18" "\xFF\xF0\0\0\0\0\0\0", (-INFINITY), 0);
    TEST_PARAM_SELECTED("INT", int32_t, SCPI_ParamArrayInt32, "#16" "\xFF\xFB" "\x00\x07" "\x80\x00", (-5, 7, -32768), 0);
    TEST_PARAM_SELECTED("INT;FORM:BORD SWAP", int64_t, SCPI_ParamArrayInt64, "#14" "\xFB\xFF" "\x07\x00", (-5, 7), 0);
    TEST_PARAM_SELECTED("INT,8", float, SCPI_ParamArrayFloat, "#13" "\xFB\x07\x80", (-5, 7, -128), 0);
    TEST_PARAM_SELECTED("INT,8", uint64_t, SCPI_ParamArrayUInt64, "#11" "\xFB", (0), SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_PARAM_SELECTED("UINT,8", int32_t, SCPI_ParamArrayInt32, "#11" "\xFB", (251), 0);
    TEST_PARAM_SELECTED("UINT,64", uint64_t, SCPI_ParamArrayUInt64, "#18" "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF", (18446744073709551615ULL), 0);
    TEST_PARAM_SELECTED("UINT,64", int64_t, SCPI_ParamArrayInt64, "#18" "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF", (0), SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_PARAM_SELECTED("INT", int32_t, SCPI_ParamArrayInt32, "#13" "012", (0), SCPI_ERROR_INVALID_BLOCK_DATA);
    TEST_PARAM_SELECTED("INT,8", int32_t, SCPI_ParamArrayInt32, "#14" "0123", (0), SCPI_ERROR_TOO_MUCH_DATA);
    SCPI_CoreRst(&scpi_context);
}

#if USE_IEEE754_NUMBERS
static void testIEEE754Numbers(void) {
    const double values[] = {0.1, 1.0 / 3, 5e-324, 1.7976931348623157e308, -2.2250738585072014e-308, 1e23, INFINITY, -INFINITY};
    const char * mnemonic;
    double value;
    float float_value;
    int32_t int_value;
    size_t i;

    TEST_ParamDouble("1e308", TRUE, 1e308, TRUE, 0);
    TEST_ParamDouble("-1.7976931348623157e308", TRUE, -1.7976931348623157e308, TRUE, 0);
    TEST_ParamDouble("1e309", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamDouble("MAX", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamDouble("INFI", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamDouble("\"INF\"", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_ParamFloat("3.4e38", TRUE, 3.4e38f, TRUE, 0);
    TEST_ParamFloat("-1e39", TRUE, 0, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamNumber("1e38 KV", TRUE, FALSE, SCPI_NUM_NUMBER, 1e38 * 1e3, SCPI_UNIT_VOLT, 10, TRUE, 0);
    TEST_ParamNumber("1e308 KV", TRUE, FALSE, SCPI_NUM_NUMBER, 0, SCPI_UNIT_NONE, 10, FALSE, SCPI_ERROR_DATA_OUT_OF_RANGE);
    TEST_ParamInt32("INF", TRUE, 0, FALSE, SCPI_ERROR_DATA_TYPE_ERROR);

    SCPI_CoreCls(&scpi_context);
    scpi_context.input_count = 0;
    paramData("INF,infinity,NINF,NAN,nan,INF", 29);
    CU_ASSERT_TRUE(SCPI_ParamDouble(&scpi_context, &value, TRUE) && value == INFINITY);
    CU_ASSERT_TRUE(SCPI_ParamDouble(&scpi_context, &value, TRUE) && value == INFINITY);
    CU_ASSERT_TRUE(SCPI_ParamFloat(&scpi_context, &float_value, TRUE) && float_value == -INFINITY);
    CU_ASSERT_TRUE(SCPI_ParamDouble(&scpi_context, &value, TRUE) && value != value);
    CU_ASSERT_TRUE(SCPI_ParamFloat(&scpi_context, &float_value, TRUE) && float_value != float_value);
    CU_ASSERT_FALSE(SCPI_ParamInt32(&scpi_context, &int_value, TRUE));
    SCPI_ErrorClear(&scpi_context);

    TEST_Result(Double, INFINITY, "INF");
    TEST_Result(Double, -INFINITY, "-INF");
    TEST_Result(Float, NAN, "NAN");
    TEST_Result(Float, 0.1f, "0.100000001");
    TEST_ResultN(Double, 1e300, 3, "1E+300");
    TEST_ResultN(Double, 9.6e37, 1, "1E+38");
    TEST_ResultN(Double, NAN, 1, "NAN");

    /* no bits are lost */
    for (i = 0; i < _countof(values); i++) {
        output_buffer_clear();
        scpi_context.output_state = SCPI_OUTPUT_NONE;
        SCPI_ResultDouble(&scpi_context, values[i]);
        mnemonic = strcmp(output_buffer, "-INF") == 0 ? "NINF" : output_buffer;
        scpi_context.input_count = 0;
        paramData(mnemonic, strlen(mnemonic));
        CU_ASSERT_TRUE(SCPI_ParamDouble(&scpi_context, &value, TRUE));
        CU_ASSERT_EQUAL(value, values[i]);
    }
}
#endif /* USE_IEEE754_NUMBERS */

static void testNumberToStr(void) {

#define TEST_SCPI_NumberToStr(_special, _value, _unit, expected_result) do {\
    scpi_number_t number;\
    number.base = 10;\
    number.special = (_special);\
    number.unit = (_unit);\
    if (number.special) { number.content.tag = (int)(_value); } else { number.content.value = (_value); }\
    char buffer[100 + 1];\
    size_t res_len;\
    res_len = SCPI_NumberToStr(&scpi_context, scpi_special_numbers_def, &number, buffer, 100);\
    CU_ASSERT_STRING_EQUAL(buffer, expected_result);\
    CU_ASSERT_EQUAL(res_len, strlen(expected_result));\
} while(0)

#define TEST_SCPI_NumberToStr_limited(_special, _value, _unit, expected_result, limit) do {\
    scpi_number_t number;\
    number.base = 10;\
    number.special = (_special);\
    number.unit = (_unit);\
    if (number.special) { number.content.tag = (int)(_value); } else { number.content.value = (_value); }\
    char buffer[100];\
    memset(buffer, 0xaa, 100);\
    size_t res_len;\
    res_len = SCPI_NumberToStr(&scpi_context, scpi_special_numbers_def, &number, buffer, limit);\
    size_t expected_max = (limit) - 1;\
    size_t expected_len = strlen(expected_result);\
    if (expected_len > expected_max) expected_len = expected_max;\
    CU_ASSERT_NSTRING_EQUAL(buffer, expected_result, expected_len);\
    CU_ASSERT_EQUAL(buffer[expected_len], 0);\
    CU_ASSERT_EQUAL((unsigned char)buffer[limit], 0xaa);\
    CU_ASSERT_EQUAL(res_len, expected_len);\
} while(0)

    TEST_SCPI_NumberToStr(FALSE, 10.5, SCPI_UNIT_NONE, "10.5");
    TEST_SCPI_NumberToStr(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V");
    TEST_SCPI_NumberToStr(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault");
#if !USE_IEEE754_NUMBERS
    TEST_SCPI_NumberToStr(TRUE, SCPI_NUM_INF, SCPI_UNIT_NONE, "9.9E+37");
    TEST_SCPI_NumberToStr(TRUE, SCPI_NUM_NINF, SCPI_UNIT_NONE, "-9.9E+37");
    TEST_SCPI_NumberToStr(TRUE, SCPI_NUM_NAN, SCPI_UNIT_NONE, "9.91E+37");
#endif

    {
        scpi_number_t number;
        char buffer[10];
        number.special = TRUE;
        number.content.tag = SCPI_NUM_DEF;
        CU_ASSERT_EQUAL(SCPI_NumberToStr(&scpi_context, NULL, &number, buffer, sizeof (buffer)), 0);
        CU_ASSERT_STRING_EQUAL(buffer, "");
    }

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 1);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 1);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 1);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 2);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 2);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 2);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 3);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 3);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 3);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 4);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 4);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 4);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 5);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 5);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 5);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_OHM, "10.5 OHM", 6);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_OHM, "10.5 OHM", 7);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_OHM, "10.5 OHM", 8);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_OHM, "10.5 OHM", 9);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 6);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 6);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 6);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 7);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 7);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 7);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 8);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 8);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 8);

    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_NONE, "10.5", 9);
    TEST_SCPI_NumberToStr_limited(FALSE, 10.5, SCPI_UNIT_VOLT, "10.5 V", 9);
    TEST_SCPI_NumberToStr_limited(TRUE, SCPI_NUM_DEF, SCPI_UNIT_NONE, "DEFault", 9);
}

#if USE_COMMAND_SUBTABLES
static scpi_result_t subtable_command(scpi_t * context) {
    int32_t numbers[3] = {0, 0, 0};

    SCPI_CommandNumbers(context, numbers, 3, -1);
    SCPI_ResultInt32(context, numbers[0]);
    SCPI_ResultInt32(context, numbers[1]);
    SCPI_ResultInt32(context, numbers[2]);
    SCPI_ResultText(context, context->param_list.cmd->pattern);
    SCPI_ResultBool(context, SCPI_IsCmd(context, "OUTP3:VOLT:LEV2?"));
    return SCPI_RES_OK;
}

static const scpi_command_t subtable_level[] = {
    {.pattern = "", .callback = subtable_command,},
    {.pattern = "?", .callback = subtable_command,},
    {.pattern = "[:IMMediate]:AMPLitude#?", .callback = subtable_command,},
    SCPI_CMD_LIST_END
};

static const scpi_command_t subtable_voltage[] = {
    {.pattern = ":PROTection?", .callback = subtable_command,},
    {.pattern = ":LEVel#", .commands = subtable_level,},
    {.pattern = ":LEVel#:STEP?", .callback = subtable_command,},
    SCPI_CMD_LIST_END
};

static const scpi_command_t subtable_root[] = {
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ,},
    {.pattern = "OUTPut#[:SOURce]:VOLTage", .commands = subtable_voltage,},
    {.pattern = "[:SENSe#]:CURRent[:DC]", .commands = subtable_voltage,},
    {.pattern = "OUTPut#:VOLTage:RANGe?", .callback = subtable_command,},
    {.pattern = "WRONg?", .commands = subtable_voltage,},
    SCPI_CMD_LIST_END
};

static void testCommandSubtables(void) {
    scpi_t context;
    char buffer[64];
    scpi_error_t queue[3];

#define TEST_SUBTABLE(cmd, output, error) do {                  \
    output_buffer_clear();                                      \
    error_buffer_clear();                                       \
    SCPI_Input(&context, cmd "\n", strlen(cmd "\n"));           \
    CU_ASSERT_STRING_EQUAL(output_buffer, output);              \
    CU_ASSERT_EQUAL(err_buffer[0], error);                      \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&context), (error) ? 1 : 0); \
    SCPI_ErrorClear(&context);                                  \
} while (0)

    SCPI_Init(&context, subtable_root, &scpi_interface, scpi_units_def,
            "MA", "IN", NULL, "VER", buffer, sizeof (buffer), queue, 3);

    TEST_SUBTABLE("*IDN?", "MA,IN,0,VER" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("OUTP3:VOLT:PROT?", "3,0,0,\":PROTection?\",0" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE(":output:source:voltage:prot?", "-1,0,0,\":PROTection?\",0" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("OUTP3:VOLT:LEV2", "3,2,0,\"\",0" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("OUTP3:VOLT:LEV2?", "3,2,0,\"?\",1" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("OUTP3:VOLT:LEV2:AMPL4?", "3,2,4,\"[:IMMediate]:AMPLitude#?\",0" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("OUTP3:VOLT:LEV:IMM:AMPL?", "3,-1,-1,\"[:IMMediate]:AMPLitude#?\",0" SCPI_LINE_ENDING, 0);
    /* continue after a subtable without a match */
    TEST_SUBTABLE("OUTP3:VOLT:LEV2:STEP?", "3,2,0,\":LEVel#:STEP?\",0" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("OUTP3:VOLT:RANG?", "3,0,0,\"OUTPut#:VOLTage:RANGe?\",0" SCPI_LINE_ENDING, 0);
    /* one subtable with more prefixes */
    TEST_SUBTABLE("CURR:PROT?", "-1,0,0,\":PROTection?\",0" SCPI_LINE_ENDING, 0);
    TEST_SUBTABLE("SENS7:CURR:DC:LEV5:AMPL6?", "7,5,6,\"[:IMMediate]:AMPLitude#?\",0" SCPI_LINE_ENDING, 0);
    /* relative header */
    TEST_SUBTABLE("OUTP3:VOLT:PROT?;LEV2?", "3,0,0,\":PROTection?\",0;3,2,0,\"?\",1" SCPI_LINE_ENDING, 0);
    /* a prefix is no command */
    TEST_SUBTABLE("OUTP3:VOLT", "", SCPI_ERROR_UNDEFINED_HEADER);
    TEST_SUBTABLE("OUTP3:VOLT?", "", SCPI_ERROR_UNDEFINED_HEADER);
    TEST_SUBTABLE("WRON?", "", SCPI_ERROR_UNDEFINED_HEADER);
    TEST_SUBTABLE("PROT?", "", SCPI_ERROR_UNDEFINED_HEADER);
    TEST_SUBTABLE("OUTP3:VOLT:LEV2:IMM?", "", SCPI_ERROR_UNDEFINED_HEADER);
    TEST_SUBTABLE("OUTP99999999999:VOLT:LEV?", "", SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE);
    TEST_SUBTABLE("OUTP3:VOLT:LEV99999999999?", "", SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE);
}
#endif /* USE_COMMAND_SUBTABLES */

#if USE_COMMAND_PARAMS
static scpi_result_t params_command(scpi_t * context) {
    int32_t value;

    SCPI_ResultInt32(context, 1);
    while (SCPI_ParamInt32(context, &value, FALSE)) {
    }
    return SCPI_RES_OK;
}

static const scpi_command_t params_commands[] = {
    {.pattern = "ANY?", .callback = params_command,},
    {.pattern = "NONE?", .callback = params_command, .params = SCPI_PARAMS_NONE,},
    {.pattern = "TWO?", .callback = params_command, .params = SCPI_PARAMS_EXACT(2),},
    {.pattern = "MIN?", .callback = params_command, .params = SCPI_PARAMS_MIN(1),},
    {.pattern = "RANGe?", .callback = params_command, .params = SCPI_PARAMS(1, 2),},
    {.pattern = "WRONg?", .callback = params_command, .params = 2,},
    {.pattern = "EMPTy", .params = SCPI_PARAMS_NONE,},
    SCPI_CMD_LIST_END
};

static void testCommandParams(void) {
    scpi_t context;
    char buffer[64];
    scpi_error_t queue[3];

#define TEST_PARAMS(cmd, output, error) do {                    \
    output_buffer_clear();                                      \
    error_buffer_clear();                                       \
    CU_ASSERT_EQUAL(SCPI_Input(&context, cmd "\n", strlen(cmd "\n")), (error) == 0); \
    CU_ASSERT_STRING_EQUAL(output_buffer, output);              \
    CU_ASSERT_EQUAL(err_buffer[0], error);                      \
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&context), (error) ? 1 : 0); \
    SCPI_ErrorClear(&context);                                  \
} while (0)

    SCPI_Init(&context, params_commands, &scpi_interface, scpi_units_def,
            "MA", "IN", NULL, "VER", buffer, sizeof (buffer), queue, 3);

    TEST_PARAMS("ANY?", "1" SCPI_LINE_ENDING, 0);
    TEST_PARAMS("ANY? 1,2,3", "1" SCPI_LINE_ENDING, 0);
    TEST_PARAMS("NONE?", "1" SCPI_LINE_ENDING, 0);
    TEST_PARAMS("NONE? 1", "", SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    TEST_PARAMS("TWO?", "", SCPI_ERROR_MISSING_PARAMETER);
    TEST_PARAMS("TWO? 1", "", SCPI_ERROR_MISSING_PARAMETER);
    TEST_PARAMS("TWO? 1,2", "1" SCPI_LINE_ENDING, 0);
    TEST_PARAMS("TWO? 1,2,3", "", SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    TEST_PARAMS("MIN?", "", SCPI_ERROR_MISSING_PARAMETER);
    TEST_PARAMS("MIN? 1,2,3,4,5", "1" SCPI_LINE_ENDING, 0);
    TEST_PARAMS("RANG?", "", SCPI_ERROR_MISSING_PARAMETER);
    TEST_PARAMS("RANG? 1,2", "1" SCPI_LINE_ENDING, 0);
    TEST_PARAMS("RANG? 1,2,3", "", SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    TEST_PARAMS("WRON? 1,2", "", SCPI_ERROR_SYSTEM_ERROR);
    TEST_PARAMS("EMPT", "", 0);
    TEST_PARAMS("EMPT 1", "", SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    TEST_PARAMS("ANY?;NONE? 1;NONE?", "1;1" SCPI_LINE_ENDING, SCPI_ERROR_PARAMETER_NOT_ALLOWED);
}
#endif /* USE_COMMAND_PARAMS */

static void testErrorQueueZeroSize(void) {
    scpi_t context;
    char buffer[16];
    scpi_error_t queue[1];

    SCPI_Init(&context, scpi_commands, &scpi_interface, scpi_units_def,
            "MA", "IN", NULL, "VER", buffer, sizeof (buffer), queue, 0);
    SCPI_ErrorPushEx(&context, SCPI_ERROR_UNDEFINED_HEADER, "info", 4);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&context), 0);

    SCPI_Init(&context, scpi_commands, &scpi_interface, scpi_units_def,
            "MA", "IN", NULL, "VER", buffer, sizeof (buffer), queue, -1);
    SCPI_ErrorPushEx(&context, SCPI_ERROR_UNDEFINED_HEADER, "info", 4);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&context), 0);
}

static void testErrorEsrBits(void) {
    const int16_t codes[] = {-100, -199, -200, -299, -300, -399, 1, 32767, -400, -499, -500, -599, -600, -699, -700, -799, -800, -899, -1, -99, -900};
    const scpi_reg_val_t bits[] = {ESR_CER, ESR_CER, ESR_EER, ESR_EER, ESR_DER, ESR_DER, ESR_DER, ESR_DER, ESR_QER, ESR_QER, ESR_PON, ESR_PON, ESR_URQ, ESR_URQ, ESR_REQ, ESR_REQ, ESR_OPC, ESR_OPC, 0, 0, 0};
    size_t i;

    for (i = 0; i < sizeof (codes) / sizeof (codes[0]); i++) {
        error_buffer_clear();
        SCPI_ErrorPush(&scpi_context, codes[i]);
        CU_ASSERT_EQUAL(SCPI_RegGet(&scpi_context, SCPI_REG_ESR), bits[i]);
    }
    error_buffer_clear();
}

static void testErrorQueue(void) {
    scpi_error_t val;
    int i;
    SCPI_ErrorPush(NULL, -1);
    SCPI_ErrorClear(&scpi_context);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);
    SCPI_ErrorPush(&scpi_context, -1);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 1);
    SCPI_ErrorPush(&scpi_context, -2);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 2);
    SCPI_ErrorPush(&scpi_context, -3);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 3);
    SCPI_ErrorPush(&scpi_context, -4);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 4);
    SCPI_ErrorPush(&scpi_context, -5);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 4);
    SCPI_ErrorPush(&scpi_context, -6);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 4);

    SCPI_ErrorPop(&scpi_context, &val);
    CU_ASSERT_EQUAL(val.error_code, -1);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 3);
    SCPI_ErrorPop(&scpi_context, &val);
    CU_ASSERT_EQUAL(val.error_code, -2);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 2);
    SCPI_ErrorPop(&scpi_context, &val);
    CU_ASSERT_EQUAL(val.error_code, -3);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 1);
    SCPI_ErrorPop(&scpi_context, &val);
    CU_ASSERT_EQUAL(val.error_code, SCPI_ERROR_QUEUE_OVERFLOW);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);
    SCPI_ErrorPop(&scpi_context, &val);
    CU_ASSERT_EQUAL(val.error_code, 0);
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);

    for (i = 0; i < 100; i++) {
        SCPI_ErrorPushEx(&scpi_context, -1, "info", 4);
        SCPI_ErrorPop(&scpi_context, &val);
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
        CU_ASSERT_STRING_EQUAL(val.device_dependent_info, "info");
#endif
        SCPI_ErrorFree(&scpi_context, &val);
    }

    SCPI_ErrorClear(&scpi_context);
}

#define TEST_INCOMPLETE_ARB(_val, _part_len) do {\
    double val = _val;\
    char command_text[] = "SAMple #18[DOUBLE]\n";\
    char * command = command_text;\
    size_t command_len = strlen(command);\
    memcpy(command + 10, &val, sizeof(val));\
    test_sample_received = NAN;\
    size_t part_len = _part_len;\
    SCPI_ErrorClear(&scpi_context);\
    while (command_len) {\
        part_len = part_len > command_len ? command_len : part_len;\
        SCPI_Input(&scpi_context, command, part_len);\
        command += part_len;\
        command_len -= part_len;\
    }\
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);\
    CU_ASSERT_EQUAL(test_sample_received, val);\
} while(0)

static void testIncompleteArbitraryParameter(void) {
    TEST_INCOMPLETE_ARB(0.5, 19);
    TEST_INCOMPLETE_ARB(0.5, 18);
    TEST_INCOMPLETE_ARB(0.5, 17);
    TEST_INCOMPLETE_ARB(0.5, 16);
    TEST_INCOMPLETE_ARB(0.5, 15);
    TEST_INCOMPLETE_ARB(0.5, 14);
    TEST_INCOMPLETE_ARB(0.5, 13);
    TEST_INCOMPLETE_ARB(0.5, 12);
    TEST_INCOMPLETE_ARB(0.5, 11);
    TEST_INCOMPLETE_ARB(0.5, 10);
    TEST_INCOMPLETE_ARB(0.5, 9);
    TEST_INCOMPLETE_ARB(0.5, 8);
    TEST_INCOMPLETE_ARB(0.5, 7);
    TEST_INCOMPLETE_ARB(0.5, 6);
    TEST_INCOMPLETE_ARB(0.5, 5);
    TEST_INCOMPLETE_ARB(0.5, 4);
    TEST_INCOMPLETE_ARB(0.5, 3);
    TEST_INCOMPLETE_ARB(0.5, 2);
    TEST_INCOMPLETE_ARB(0.5, 1);

    TEST_INCOMPLETE_ARB(0.501220703125, 19);
    TEST_INCOMPLETE_ARB(0.501220703125, 18);
    TEST_INCOMPLETE_ARB(0.501220703125, 17);
    TEST_INCOMPLETE_ARB(0.501220703125, 16);
    TEST_INCOMPLETE_ARB(0.501220703125, 15);
    TEST_INCOMPLETE_ARB(0.501220703125, 14);
    TEST_INCOMPLETE_ARB(0.501220703125, 13);
    TEST_INCOMPLETE_ARB(0.501220703125, 12);
    TEST_INCOMPLETE_ARB(0.501220703125, 11);
    TEST_INCOMPLETE_ARB(0.501220703125, 10);
    TEST_INCOMPLETE_ARB(0.501220703125, 9);
    TEST_INCOMPLETE_ARB(0.501220703125, 8);
    TEST_INCOMPLETE_ARB(0.501220703125, 7);
    TEST_INCOMPLETE_ARB(0.501220703125, 6);
    TEST_INCOMPLETE_ARB(0.501220703125, 5);
    TEST_INCOMPLETE_ARB(0.501220703125, 4);
    TEST_INCOMPLETE_ARB(0.501220703125, 3);
    TEST_INCOMPLETE_ARB(0.501220703125, 2);
    TEST_INCOMPLETE_ARB(0.501220703125, 1);

    TEST_INCOMPLETE_ARB(0.500000024214387, 19);
    TEST_INCOMPLETE_ARB(0.500000024214387, 18);
    TEST_INCOMPLETE_ARB(0.500000024214387, 17);
    TEST_INCOMPLETE_ARB(0.500000024214387, 16);
    TEST_INCOMPLETE_ARB(0.500000024214387, 15);
    TEST_INCOMPLETE_ARB(0.500000024214387, 14);
    TEST_INCOMPLETE_ARB(0.500000024214387, 13);
    TEST_INCOMPLETE_ARB(0.500000024214387, 12);
    TEST_INCOMPLETE_ARB(0.500000024214387, 11);
    TEST_INCOMPLETE_ARB(0.500000024214387, 10);
    TEST_INCOMPLETE_ARB(0.500000024214387, 9);
    TEST_INCOMPLETE_ARB(0.500000024214387, 8);
    TEST_INCOMPLETE_ARB(0.500000024214387, 7);
    TEST_INCOMPLETE_ARB(0.500000024214387, 6);
    TEST_INCOMPLETE_ARB(0.500000024214387, 5);
    TEST_INCOMPLETE_ARB(0.500000024214387, 4);
    TEST_INCOMPLETE_ARB(0.500000024214387, 3);
    TEST_INCOMPLETE_ARB(0.500000024214387, 2);
    TEST_INCOMPLETE_ARB(0.500000024214387, 1);
}

#define TEST_INCOMPLETE_TEXT(_text, _part_len) do {\
    char command_text[] = "TEXT? \"\", \"" _text "\"\n";\
    char * command = command_text;\
    size_t command_len = strlen(command);\
    output_buffer_clear();\
    size_t part_len = _part_len;\
    SCPI_ErrorClear(&scpi_context);\
    while (command_len) {\
        part_len = part_len > command_len ? command_len : part_len;\
        SCPI_Input(&scpi_context, command, part_len);\
        command += part_len;\
        command_len -= part_len;\
    }\
    CU_ASSERT_EQUAL(SCPI_ErrorCount(&scpi_context), 0);\
    CU_ASSERT_STRING_EQUAL("\"" _text "\"" SCPI_LINE_ENDING, output_buffer);\
} while(0)

static void testIncompleteTextParameter(void) {
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 20);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 19);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 18);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 17);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 16);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 15);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 14);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 13);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 12);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 11);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 10);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 9);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 8);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 7);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 6);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 5);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 4);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 3);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 2);
    TEST_INCOMPLETE_TEXT("AbcdEfgh", 1);
}

int main() {
    unsigned int result;
    CU_pSuite pSuite = NULL;

    /* Initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry())
        return CU_get_error();

    /* Add a suite to the registry */
    pSuite = CU_add_suite("Parser", init_suite, clean_suite);
    if (NULL == pSuite) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* Add the tests to the suite */
    if ((NULL == CU_add_test(pSuite, "SCPI_ParamInt32", testSCPI_ParamInt32))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamUInt32", testSCPI_ParamUInt32))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamInt64", testSCPI_ParamInt64))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamUInt64", testSCPI_ParamUInt64))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamFloat", testSCPI_ParamFloat))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamDouble", testSCPI_ParamDouble))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamCharacters", testSCPI_ParamCharacters))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamCopyText", testSCPI_ParamCopyText))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamArbitraryBlock", testSCPI_ParamArbitraryBlock))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamBool", testSCPI_ParamBool))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamChoice", testSCPI_ParamChoice))
            || (NULL == CU_add_test(pSuite, "Commands handling", testCommandsHandling))
            || (NULL == CU_add_test(pSuite, "SCPI_CommandNumbers outside callback", testCommandOutsideCallback))
            || (NULL == CU_add_test(pSuite, "Error handling", testErrorHandling))
            || (NULL == CU_add_test(pSuite, "Device dependent error handling", testErrorHandlingDeviceDependent))
            || (NULL == CU_add_test(pSuite, "Input split", testInputSplit))
            || (NULL == CU_add_test(pSuite, "Input units", testInputUnits))
            || (NULL == CU_add_test(pSuite, "Input overrun", testInputOverrun))
            || (NULL == CU_add_test(pSuite, "Input clear", testInputClear))
            || (NULL == CU_add_test(pSuite, "IEEE 488.2 Mandatory commands", testIEEE4882))
            || (NULL == CU_add_test(pSuite, "Numeric list", testNumericList))
            || (NULL == CU_add_test(pSuite, "Channel list", testChannelList))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamNumber", testParamNumber))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamIsValid", testParamIsValid))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultInt8", testResultInt8))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultUInt8", testResultUInt8))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultInt16", testResultInt16))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultUInt16", testResultUInt16))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultInt32", testResultInt32))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultUInt32", testResultUInt32))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultInt64", testResultInt64))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultUInt64", testResultUInt64))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultFloat", testResultFloat))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultDouble", testResultDouble))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultFloatN, SCPI_ResultDoubleN", testResultDigits))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultBool", testResultBool))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultMnemonic", testResultMnemonic))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultText", testResultText))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultArbitraryBlock", testResultArbitraryBlock))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultArray", testResultArray))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamArray", testParamArray))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamArray error in list", testParamArrayError))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamArray block", testParamArrayBlock))
            || (NULL == CU_add_test(pSuite, "FORMat commands", testFormatCommands))
            || (NULL == CU_add_test(pSuite, "SCPI_ResultArray selected format", testResultArraySelected))
            || (NULL == CU_add_test(pSuite, "SCPI_ParamArray selected format", testParamArraySelected))
#if USE_IEEE754_NUMBERS
            || (NULL == CU_add_test(pSuite, "IEEE 754 numbers", testIEEE754Numbers))
#endif
            || (NULL == CU_add_test(pSuite, "SCPI_NumberToStr", testNumberToStr))
            || (NULL == CU_add_test(pSuite, "SCPI_ErrorQueue", testErrorQueue))
            || (NULL == CU_add_test(pSuite, "SCPI_ErrorPush ESR bits", testErrorEsrBits))
#if USE_COMMAND_PARAMS
            || (NULL == CU_add_test(pSuite, "Command params", testCommandParams))
#endif
#if USE_COMMAND_SUBTABLES
            || (NULL == CU_add_test(pSuite, "Command subtables", testCommandSubtables))
#endif
            || (NULL == CU_add_test(pSuite, "SCPI_ErrorQueue zero size", testErrorQueueZeroSize))
            || (NULL == CU_add_test(pSuite, "Incomplete arbitrary parameter", testIncompleteArbitraryParameter))
            || (NULL == CU_add_test(pSuite, "Incomplete text parameter", testIncompleteTextParameter))
            ) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* Run all tests using the CUnit Basic interface */
    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    result = CU_get_number_of_tests_failed();
    CU_cleanup_registry();
    return result ? result : CU_get_error();
}

