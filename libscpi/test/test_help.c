/*-
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, Jan Breuer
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

/**
 * @file   test_help.c
 *
 * @brief  Test of the SYSTem:HELP subsystem
 *
 *
 */

#include <stdio.h>
#include <string.h>
#include "CUnit/Basic.h"

#include "scpi/scpi.h"

static char output[2048];
static size_t output_len;
static int_fast16_t last_error;

static size_t test_write(scpi_t * context, const char * data, size_t len) {
    (void) context;
    if (len >= sizeof (output) - output_len) {
        len = sizeof (output) - output_len - 1;
    }
    memcpy(output + output_len, data, len);
    output_len += len;
    output[output_len] = '\0';
    return len;
}

static int test_error(scpi_t * context, int_fast16_t error) {
    (void) context;
    if (error) {
        last_error = error;
    }
    return 0;
}

static scpi_interface_t test_interface = {
    .error = test_error,
    .write = test_write,
};

static void run(const scpi_command_t * commands, const char * input) {
    scpi_t context;
    char buffer[128];
    scpi_error_t queue[4];
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE
    char heap[32];
#endif

    output[0] = '\0';
    output_len = 0;
    last_error = 0;
    SCPI_Init(&context, commands, &test_interface, scpi_units_def,
            "MA", "IN", NULL, "VER", buffer, sizeof (buffer), queue, 4);
#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE
    SCPI_InitHeap(&context, heap, sizeof (heap));
#endif
    SCPI_Input(&context, input, (int) strlen(input));
    SCPI_ErrorClear(&context);
}

#define TEST_RUN(commands, input, expected, error) do {         \
    run(commands, input "\n");                                  \
    CU_ASSERT_STRING_EQUAL(output, expected);                   \
    CU_ASSERT_EQUAL(last_error, error);                         \
} while (0)

/* SCPI-99 Vol.2 21.9.1, the example */
static const scpi_command_t standard_commands[] = {
    {.pattern = "SYSTem:ERRor?", .callback = SCPI_SystemErrorNextQ,},
    {.pattern = "SYSTem:HELP:HEADers?", .callback = SCPI_SystemHelpHeadersQ,},
    {.pattern = "SYSTem:VERSion?", .callback = SCPI_SystemVersionQ,},
    {.pattern = "STATus:OPERation[:EVENt]?", .callback = SCPI_StatusOperationEventQ,},
    {.pattern = "STATus:OPERation:CONDition?", .callback = SCPI_StatusOperationConditionQ,},
    {.pattern = "STATus:OPERation:ENABle", .callback = SCPI_StatusOperationEnable,},
    {.pattern = "STATus:OPERation:ENABle?", .callback = SCPI_StatusOperationEnableQ,},
    {.pattern = "STATus:QUEStionable[:EVENt]?", .callback = SCPI_StatusQuestionableEventQ,},
    {.pattern = "STATus:QUEStionable:CONDition?", .callback = SCPI_StatusQuestionableConditionQ,},
    {.pattern = "STATus:QUEStionable:ENABle", .callback = SCPI_StatusQuestionableEnable,},
    {.pattern = "STATus:QUEStionable:ENABle?", .callback = SCPI_StatusQuestionableEnableQ,},
    {.pattern = "STATus:PRESet", .callback = SCPI_StatusPreset,},
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ,},
    {.pattern = "*RST", .callback = SCPI_CoreRst,},
    {.pattern = "*TST?", .callback = SCPI_CoreTstQ,},
    {.pattern = "*OPC", .callback = SCPI_CoreOpc,},
    {.pattern = "*OPC?", .callback = SCPI_CoreOpcQ,},
    {.pattern = "*WAI", .callback = SCPI_CoreWai,},
    {.pattern = "*CLS", .callback = SCPI_CoreCls,},
    {.pattern = "*ESE", .callback = SCPI_CoreEse,},
    {.pattern = "*ESE?", .callback = SCPI_CoreEseQ,},
    {.pattern = "*ESR?", .callback = SCPI_CoreEsrQ,},
    {.pattern = "*SRE", .callback = SCPI_CoreSre,},
    {.pattern = "*SRE?", .callback = SCPI_CoreSreQ,},
    {.pattern = "*STB?", .callback = SCPI_CoreStbQ,},
    SCPI_CMD_LIST_END
};

static const scpi_command_t pattern_commands[] = {
    {.pattern = "HEADers?", .callback = SCPI_SystemHelpHeadersQ,},
    {.pattern = "OUTPut#:MODulation#:FM#", .callback = SCPI_Stub,},
    {.pattern = "[:SENSe#]:VOLTage[:DC]?", .callback = SCPI_StubQ,},
    {.pattern = "[SOURce]:VOLTage?", .callback = SCPI_StubQ,},
    {.pattern = "[:SOURce]:VOLTage", .callback = SCPI_Stub,},
    {.pattern = ":ROUTe?", .callback = SCPI_StubQ,},
    {.pattern = "ROUTe", .callback = SCPI_Stub,},
    {.pattern = "LATer?", .callback = SCPI_StubQ,},
    {.pattern = "LATer:NODE", .callback = SCPI_Stub,},
    {.pattern = "LATer", .callback = SCPI_Stub,},
    SCPI_CMD_LIST_END
};

static void testHeaders(void) {
    TEST_RUN(standard_commands, "SYST:HELP:HEAD?", "#3425\n"
            ":SYSTem:ERRor?/qonly/\n"
            ":SYSTem:HELP:HEADers?/qonly/\n"
            ":SYSTem:VERSion?/qonly/\n"
            ":STATus:OPERation[:EVENt]?/qonly/\n"
            ":STATus:OPERation:CONDition?/qonly/\n"
            ":STATus:OPERation:ENABle\n"
            ":STATus:QUEStionable[:EVENt]?/qonly/\n"
            ":STATus:QUEStionable:CONDition?/qonly/\n"
            ":STATus:QUEStionable:ENABle\n"
            ":STATus:PRESet/nquery/\n"
            "*IDN?/qonly/\n"
            "*RST/nquery/\n"
            "*TST?/qonly/\n"
            "*OPC/nquery/\n"
            "*OPC?/qonly/\n"
            "*WAI/nquery/\n"
            "*CLS/nquery/\n"
            "*ESE\n"
            "*ESR?/qonly/\n"
            "*SRE\n"
            "*STB?/qonly/\n" SCPI_LINE_ENDING, 0);

    TEST_RUN(pattern_commands, "HEAD?;ROUT?", "#3150\n"
            ":HEADers?/qonly/\n"
            ":OUTPut{?:?}:MODulation{?:?}:FM{?:?}/nquery/\n"
            "[:SENSe{?:?}]:VOLTage[:DC]?/qonly/\n"
            "[:SOURce]:VOLTage\n"
            ":ROUTe\n"
            ":LATer:NODE/nquery/\n"
            ":LATer\n;0" SCPI_LINE_ENDING, 0);
}

#if USE_COMMAND_SUBTABLES
static const scpi_command_t level_commands[] = {
    {.pattern = "", .callback = SCPI_Stub,},
    {.pattern = "?", .callback = SCPI_StubQ,},
    {.pattern = "[:IMMediate]:AMPLitude#?", .callback = SCPI_StubQ,},
    SCPI_CMD_LIST_END
};

static const scpi_command_t voltage_commands[] = {
    {.pattern = ":PROTection?", .callback = SCPI_StubQ,},
    {.pattern = ":LEVel#", .commands = level_commands,},
    SCPI_CMD_LIST_END
};

static const scpi_command_t subtable_commands[] = {
    {.pattern = "HEADers?", .callback = SCPI_SystemHelpHeadersQ,},
    {.pattern = "OUTPut#[:SOURce]:VOLTage", .commands = voltage_commands,},
    {.pattern = "[:SENSe#]:CURRent", .commands = voltage_commands,},
    /* pair of a command in a subtable */
    {.pattern = "[:SENSe#]:CURRent:PROTection", .callback = SCPI_Stub,},
    SCPI_CMD_LIST_END
};

static void testHeadersSubtables(void) {
    TEST_RUN(subtable_commands, "HEAD?", "#3318\n"
            ":HEADers?/qonly/\n"
            ":OUTPut{?:?}[:SOURce]:VOLTage:PROTection?/qonly/\n"
            ":OUTPut{?:?}[:SOURce]:VOLTage:LEVel{?:?}\n"
            ":OUTPut{?:?}[:SOURce]:VOLTage:LEVel{?:?}[:IMMediate]:AMPLitude{?:?}?/qonly/\n"
            "[:SENSe{?:?}]:CURRent:LEVel{?:?}\n"
            "[:SENSe{?:?}]:CURRent:LEVel{?:?}[:IMMediate]:AMPLitude{?:?}?/qonly/\n"
            "[:SENSe{?:?}]:CURRent:PROTection\n" SCPI_LINE_ENDING, 0);
}
#endif /* USE_COMMAND_SUBTABLES */

#if USE_COMMAND_SYNTAX
static const scpi_command_t syntax_commands[] = {
    /* SCPI-99 Vol.2 21.9.2, the example */
    {.pattern = "[:ALPHa#]:BETA[:GAMMa]:DELTa#", .callback = SCPI_Stub, .syntax = "ON|OFF|TRIGger",},
    {.pattern = "SYSTem:HELP:SYNTax?", .callback = SCPI_SystemHelpSyntaxQ, .syntax = "<command_header>",},
    {.pattern = "*ESE", .callback = SCPI_CoreEse, .syntax = "<numeric_value>",},
    {.pattern = "*IDN?", .callback = SCPI_CoreIdnQ,},
    {.pattern = ":QUOTe", .callback = SCPI_Stub, .syntax = "\"A\"|\"\"",},
    SCPI_CMD_LIST_END
};

static void testSyntax(void) {
#define TEST_SYNTAX(commands, header, expected) \
    TEST_RUN(commands, "SYST:HELP:SYNT? " header, "\"" expected "\"" SCPI_LINE_ENDING, 0)

    TEST_SYNTAX(syntax_commands, "\":BETA:GAMMA:DELTA\"", "[ALPHa[1]]:BETA[:GAMMa]:DELTa[1] ON|OFF|TRIGger");
    TEST_SYNTAX(syntax_commands, "'alph2:beta:delt13'", "[ALPHa2]:BETA[:GAMMa]:DELTa13 ON|OFF|TRIGger");
    TEST_SYNTAX(syntax_commands, "'SYST:HELP:SYNT?'", "SYSTem:HELP:SYNTax? <command_header>");
    TEST_SYNTAX(syntax_commands, "'*ESE'", "*ESE <numeric_value>");
    TEST_SYNTAX(syntax_commands, "'*IDN?'", "*IDN?");
    TEST_SYNTAX(syntax_commands, "'QUOT'", "QUOTe \"\"A\"\"|\"\"\"\"");

    /* no valid command header */
    TEST_SYNTAX(syntax_commands, "'BETA:GAMMA'", "");
    TEST_SYNTAX(syntax_commands, "'*ESE?'", "");
    TEST_SYNTAX(syntax_commands, "'BETA:DELT99999999999'", "");
    TEST_SYNTAX(syntax_commands, "'BETA3:DELT'", "");
    TEST_SYNTAX(syntax_commands, "''", "");

    TEST_RUN(syntax_commands, "SYST:HELP:SYNT?", "", SCPI_ERROR_MISSING_PARAMETER);
    TEST_RUN(syntax_commands, "SYST:HELP:SYNT? BETA", "", SCPI_ERROR_DATA_TYPE_ERROR);
    TEST_RUN(syntax_commands, "*IDN?;:SYST:HELP:SYNT? '*IDN?'", "MA,IN,0,VER;\"*IDN?\"" SCPI_LINE_ENDING, 0);
}

#if USE_COMMAND_SUBTABLES
static const scpi_command_t syntax_level[] = {
    {.pattern = "", .callback = SCPI_Stub, .syntax = "<numeric_value>",},
    {.pattern = "?", .callback = SCPI_StubQ,},
    {.pattern = "[:IMMediate]:AMPLitude#?", .callback = SCPI_StubQ,},
    SCPI_CMD_LIST_END
};

static const scpi_command_t syntax_subtables[] = {
    {.pattern = "SYSTem:HELP:SYNTax?", .callback = SCPI_SystemHelpSyntaxQ, .syntax = "<command_header>",},
    {.pattern = "OUTPut#[:SOURce]:LEVel#", .commands = syntax_level,},
    {.pattern = "[:SENSe#]:LEVel", .commands = syntax_level,},
    SCPI_CMD_LIST_END
};

static void testSyntaxSubtables(void) {
    TEST_SYNTAX(syntax_subtables, "'OUTP2:LEV'", "OUTPut2[:SOURce]:LEVel[1] <numeric_value>");
    TEST_SYNTAX(syntax_subtables, "'OUTP:LEV4:AMPL5?'", "OUTPut[1][:SOURce]:LEVel4[:IMMediate]:AMPLitude5?");
    TEST_SYNTAX(syntax_subtables, "'LEV'", "[SENSe[1]]:LEVel <numeric_value>");
    TEST_SYNTAX(syntax_subtables, "'SENS3:LEV?'", "[SENSe3]:LEVel?");
    TEST_SYNTAX(syntax_subtables, "'OUTP2'", "");
}
#endif /* USE_COMMAND_SUBTABLES */
#endif /* USE_COMMAND_SYNTAX */

int main(void) {
    unsigned int result;
    CU_pSuite pSuite = NULL;

    if (CUE_SUCCESS != CU_initialize_registry()) {
        return CU_get_error();
    }

    pSuite = CU_add_suite("SYSTem:HELP", NULL, NULL);
    if ((NULL == pSuite)
            || (NULL == CU_add_test(pSuite, "HEADers?", testHeaders))
#if USE_COMMAND_SUBTABLES
            || (NULL == CU_add_test(pSuite, "HEADers? with subtables", testHeadersSubtables))
#endif
#if USE_COMMAND_SYNTAX
            || (NULL == CU_add_test(pSuite, "SYNTax?", testSyntax))
#if USE_COMMAND_SUBTABLES
            || (NULL == CU_add_test(pSuite, "SYNTax? with subtables", testSyntaxSubtables))
#endif
#endif
            ) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    result = CU_get_number_of_tests_failed();
    CU_cleanup_registry();
    return result ? result : CU_get_error();
}
