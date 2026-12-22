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

#include <string.h>
#include "CUnit/Basic.h"

#include "../src/scanner_private.h"

static int init_suite(void) {
    return 0;
}

static int clean_suite(void) {
    return 0;
}

#define TEST_ELEMENT(s, o, l, t) do {                                   \
    char * str = s;                                                     \
    scpi_token_t token;                                                 \
    scpiScan_Element(str, strlen(str), &token);                         \
    CU_ASSERT_EQUAL(token.ptr, str + (o));                              \
    CU_ASSERT_EQUAL(token.len, l);                                      \
    CU_ASSERT_EQUAL(token.type, t);                                     \
} while (0)

static void testElement(void) {
    TEST_ELEMENT("#H123fe5A", 2, 7, SCPI_TOKEN_HEXNUM);
    TEST_ELEMENT("#B0111010101", 2, 10, SCPI_TOKEN_BINNUM);
    TEST_ELEMENT("#Q125725433", 2, 9, SCPI_TOKEN_OCTNUM);
    TEST_ELEMENT("#H123fe5A,", 2, 7, SCPI_TOKEN_HEXNUM);
    TEST_ELEMENT("#B0111010101,", 2, 10, SCPI_TOKEN_BINNUM);
    TEST_ELEMENT("#Q125725433,", 2, 9, SCPI_TOKEN_OCTNUM);
    TEST_ELEMENT("abc_213as564", 0, 12, SCPI_TOKEN_PROGRAM_MNEMONIC);
    TEST_ELEMENT("abc_213as564 , ", 0, 12, SCPI_TOKEN_PROGRAM_MNEMONIC);
    TEST_ELEMENT("10", 0, 2, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT("10 , ", 0, 2, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT("-10.5 , ", 0, 5, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT("+.5 , ", 0, 3, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT("-. , ", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("-1 e , ", 0, 4, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX);
    TEST_ELEMENT("-1 e 3, ", 0, 6, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT("1.5E12", 0, 6, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT("#12AB", 3, 2, SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA);
    TEST_ELEMENT("#12AB, ", 3, 2, SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA);
    TEST_ELEMENT("#13AB", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("#12\r\n, ", 3, 2, SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA);
    TEST_ELEMENT("#02AB, ", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("#12", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("#1", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("#", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("#9999999999AB", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("( 1 + 2 )", 0, 9, SCPI_TOKEN_PROGRAM_EXPRESSION);
    TEST_ELEMENT("( 1 + 2 ) , ", 0, 9, SCPI_TOKEN_PROGRAM_EXPRESSION);
    TEST_ELEMENT("( 1 + 2  , ", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("\"ahoj\"", 0, 6, SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("\"ahoj\" ", 0, 6, SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("'ahoj' ", 0, 6, SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("'ahoj ", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("'ah''oj' ", 0, 8, SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("'ah\"oj' ", 0, 7, SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("\"ah\"\"oj\" ", 0, 8, SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("\"\"", 0, 2, SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("''", 0, 2, SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("'abcd", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("\"abcd", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("  #H123fe5A ", 4, 7, SCPI_TOKEN_HEXNUM);
    TEST_ELEMENT("'test\r\n' ", 0, 8, SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA);
    TEST_ELEMENT("'\xFA\xF0' ", 0, 0, SCPI_TOKEN_UNKNOWN);
    TEST_ELEMENT("1.5E12 V", 0, 8, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX);
    TEST_ELEMENT(" 1", 1, 1, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT(" 0", 1, 1, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA);
    TEST_ELEMENT(" ON", 1, 2, SCPI_TOKEN_PROGRAM_MNEMONIC);
    TEST_ELEMENT("OFF ", 0, 3, SCPI_TOKEN_PROGRAM_MNEMONIC);
}

/* scan program data up to END, count elements and check validity */
#define TEST_DATA(s, count, v) do {                                     \
    const char * str = s;                                               \
    size_t n = strlen(str);                                             \
    scpi_scanner_t scanner;                                             \
    scpi_scan_unit_t unit;                                              \
    scpi_scan_event_t ev;                                               \
    size_t i;                                                           \
    scpiScan_InitData(&scanner, &unit, 0);                              \
    ev.type = SCPI_SCAN_NONE;                                           \
    for (i = 0; (i < 2 * n + 4) && (ev.type != SCPI_SCAN_UNIT); i++) {  \
        scpiScan_Run(&scanner, &unit, str, n, TRUE, FALSE, &ev);       \
    }                                                                   \
    CU_ASSERT_EQUAL(ev.type, SCPI_SCAN_UNIT);                           \
    CU_ASSERT_EQUAL(unit.elements, count);                              \
    CU_ASSERT_EQUAL(unit.error == 0, v);                                \
} while (0)

static void testData(void) {
    TEST_DATA("1.5E12 V", 1, TRUE);
    TEST_DATA("1.5E12 V, abc_213as564, 10, #H123fe5A", 4, TRUE);
    TEST_DATA("1.5E12 V, ", 1, FALSE);
    TEST_DATA("#12\r\n, 1.5E12 V", 2, TRUE);
    TEST_DATA(" ( 1 + 2 ) ,#12\r\n, 1.5E12 V", 3, TRUE);
    TEST_DATA("\"ahoj\" , #12AB", 2, TRUE);
    TEST_DATA("1 , 3", 2, TRUE);
    TEST_DATA("1 ,3 ", 2, TRUE);
}

int main() {
    unsigned int result;
    CU_pSuite pSuite = NULL;

    if (CUE_SUCCESS != CU_initialize_registry())
        return CU_get_error();

    pSuite = CU_add_suite("ProgramData", init_suite, clean_suite);
    if (NULL == pSuite) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if ((NULL == CU_add_test(pSuite, "Element", testElement))
            || (NULL == CU_add_test(pSuite, "Data", testData))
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
