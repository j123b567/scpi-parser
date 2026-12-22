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
#include <string.h>
#include "CUnit/Basic.h"

#include "scpi/error.h"
#include "../src/scanner_private.h"

static int init_suite(void) {
    return 0;
}

static int clean_suite(void) {
    return 0;
}

static const char * tokName(scpi_token_type_t t) {
    switch (t) {
        case SCPI_TOKEN_PROGRAM_MNEMONIC: return "MN";
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA: return "DEC";
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX: return "DECS";
        case SCPI_TOKEN_HEXNUM: return "HEX";
        case SCPI_TOKEN_OCTNUM: return "OCT";
        case SCPI_TOKEN_BINNUM: return "BIN";
        case SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA: return "BLK";
        case SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA: return "SQ";
        case SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA: return "DQ";
        case SCPI_TOKEN_PROGRAM_EXPRESSION: return "EXP";
        case SCPI_TOKEN_COMPOUND_PROGRAM_HEADER: return "C";
        case SCPI_TOKEN_COMPOUND_QUERY_PROGRAM_HEADER: return "CQ";
        case SCPI_TOKEN_COMMON_PROGRAM_HEADER: return "M";
        case SCPI_TOKEN_COMMON_QUERY_PROGRAM_HEADER: return "MQ";
        case SCPI_TOKEN_INCOMPLETE_COMPOUND_PROGRAM_HEADER: return "IC";
        case SCPI_TOKEN_INCOMPLETE_COMMON_PROGRAM_HEADER: return "IM";
        default: return "-";
    }
}

/*
 * Scan input followed by END. Each unit is written as
 * [!<error>]<term><end>:<header type><start>+<len>|, <error> of an invalid unit
 * and term L (NL), S (;) or E (END), preceded by its data elements
 * " <type><start>+<len>".
 */
static void describe(const char * in, size_t len, scpi_bool_t rewind, char * out) {
    scpi_scanner_t s;
    scpi_scan_unit_t u;
    scpi_scan_event_t ev;
    size_t o = 0;

    out[0] = 0;
    scpiScan_Init(&s, &u, 0);
    for (;;) {
        scpiScan_Run(&s, &u, in, len, TRUE, rewind, &ev);
        if (ev.type == SCPI_SCAN_ELEMENT) {
            o += sprintf(out + o, " %s%d+%d", tokName(s.element_type),
                    (int) s.element_start, (int) (s.element_end - s.element_start));
        } else if (ev.type == SCPI_SCAN_UNIT) {
            if (u.error != SCPI_ERROR_NO_ERROR) {
                o += sprintf(out + o, "!%d", (int) u.error);
            }
            o += sprintf(out + o, "%c%d:%s%d+%d|",
                    ev.termination == SCPI_MESSAGE_TERMINATION_NL ? 'L' : (ev.termination == SCPI_MESSAGE_TERMINATION_SEMICOLON ? 'S' : 'E'),
                    (int) s.pos, tokName(u.header_type), (int) u.header_start, (int) u.header_len);
            if (ev.termination == SCPI_MESSAGE_TERMINATION_END) {
                break;
            }
        }
    }
}

#define TEST_SCAN_EX(in, expected, rewind) do {                         \
    char out[4096];                                                     \
    describe(in, sizeof(in) - 1, rewind, out);                          \
    CU_ASSERT_STRING_EQUAL(out, expected);                              \
} while (0)

#define TEST_SCAN(in, expected) TEST_SCAN_EX(in, expected, TRUE)
#define TEST_SCAN_NOREWIND(in, expected) TEST_SCAN_EX(in, expected, FALSE)

static void testScanner(void) {
    TEST_SCAN("*IDN?\n", "L6:MQ0+5|E6:-6+0|");
    TEST_SCAN(" *idn?\r\n", "L8:MQ1+5|E8:-8+0|");
    TEST_SCAN("*ESE 16;*ESE?\n", " DEC5+2S8:M0+4|L14:MQ8+5|E14:-14+0|");
    TEST_SCAN("MEAS:VOLT:DC? 1.5 V, 100mV\n", " DECS14+5 DECS21+5L27:CQ0+13|E27:-27+0|");
    TEST_SCAN(":SOUR1:VOLT 10;CURR 2\n", " DEC12+2S15:C0+11| DEC20+1L22:C15+4|E22:-22+0|");
    TEST_SCAN("SYST:ERR?;\n", "S10:CQ0+9|!-102L11:-10+0|E11:-11+0|");
    TEST_SCAN("*;:;A:;A:?;*?\n", "S2:IM0+1|S4:IC2+1|S7:IC4+2|!-101S11:IC7+2|!-101L14:IM11+1|E14:-14+0|");
    TEST_SCAN("5\n", "!-101L2:-0+0|E2:-2+0|");
    TEST_SCAN("A 1, ,2\n", " DEC2+1!-102L8:C0+1|E8:-8+0|");
    TEST_SCAN("A 1,;B\n", " DEC2+1!-102S5:C0+1|L7:C5+1|E7:-7+0|");
    TEST_SCAN("A 1,\n", " DEC2+1!-102L5:C0+1|E5:-5+0|");
    TEST_SCAN("A 1,", " DEC2+1!-102E4:C0+1|");
    TEST_SCAN("A\n", "L2:C0+1|E2:-2+0|");
    TEST_SCAN("A ;\n", "S3:C0+1|!-102L4:-3+0|E4:-4+0|");
    TEST_SCAN("A\t1\n", " DEC2+1L4:C0+1|E4:-4+0|");
    TEST_SCAN("A 1\r\n", " DEC2+1L5:C0+1|E5:-5+0|");
    TEST_SCAN("A 1\r2\n", " DEC2+1!-103L6:C0+1|E6:-6+0|");
    TEST_SCAN("A 1 \r \r\n", " DEC2+1L8:C0+1|E8:-8+0|");
    TEST_SCAN("A abc_12 , q_\n", " MN2+6 MN11+2L14:C0+1|E14:-14+0|");
    TEST_SCAN("A 1 E3;A 1 e 3;A 1 EV;A 1 E;A 1E+;A 1E-;A 1E-x;A 1E +2;A 1E -;A 1 e\n", " DEC2+4S7:C0+1| DEC9+5S15:C7+1| DECS17+4S22:C15+1| DECS24+3S28:C22+1|!-121S34:C28+1| DECS36+3S40:C34+1| DECS42+3!-103S47:C40+1| DEC49+5S55:C47+1|!-121S62:C55+1| DECS64+3L68:C62+1|E68:-68+0|");
    TEST_SCAN("A -1.5E-3;A +.5;A 1.;A .;A +;A -x\n", " DEC2+7S10:C0+1| DEC12+3S16:C10+1| DEC18+2S21:C16+1|!-121S25:C21+1|!-121S29:C25+1|!-121L34:C29+1|E34:-34+0|");
    TEST_SCAN("A 5 V-1;A 5 V-;A 5 V/S.M-2;A 5/;A 5 /;A 5/ V;A 5 V.;A 5V-12\n", " DECS2+5S8:C0+1| DECS10+4S15:C8+1| DECS17+9S27:C15+1| DECS29+2S32:C27+1| DECS34+3S38:C32+1| DECS40+2!-103S45:C38+1| DECS47+4S52:C45+1| DECS54+4!-103L60:C52+1|E60:-60+0|");
    TEST_SCAN("A #H1F,#q17,#B101,#h,#H1G,#Q8,#b2\n", " HEX4+2 OCT9+2 BIN14+3!-121L34:C0+1|E34:-34+0|");
    TEST_SCAN("A \"ab\"\"c\",'x''y';A \"a;b\nc\";A ''\n", " DQ2+7 SQ10+6S17:C0+1| DQ19+7S27:C17+1| SQ29+2L32:C27+1|E32:-32+0|");
    TEST_SCAN("A \"a\xff;B 1\n", "!-151S6:C0+1| DEC8+1L10:C6+1|E10:-10+0|");
    TEST_SCAN("A \"ab\n", "!-151L6:C0+1|E6:-6+0|");
    TEST_SCAN("A \"a;b", "!-151S5:C0+1|E6:C5+1|");
    TEST_SCAN("A #15ab\ncd,#10,#211ab;c\n", " BLK5+5 BLK14+0!-161E24:C0+1|");
    TEST_SCAN("A #9000000003abc;B\n", " BLK13+3S17:C0+1|L19:C17+1|E19:-19+0|");
    TEST_SCAN("A #3a;B\n", "!-161S6:C0+1|L8:C6+1|E8:-8+0|");
    TEST_SCAN("A #0ab\r\ncd\n", "!-102L8:C0+1|L11:C8+2|E11:-11+0|");
    TEST_SCAN("A #0ab\rcd\n", "!-102L10:C0+1|E10:-10+0|");
    TEST_SCAN("A #0", "!-102E4:C0+1|");
    TEST_SCAN("A #", "!-102E3:C0+1|");
    TEST_SCAN("A #2", "!-161E4:C0+1|");
    TEST_SCAN("A #21", "!-161E5:C0+1|");
    TEST_SCAN("A (@1:3,5!2),(1 ;\n", " EXP2+10!-171S17:C0+1|!-102L18:-17+0|E18:-18+0|");
    TEST_SCAN("A (1)(2)\n", " EXP2+3!-103L9:C0+1|E9:-9+0|");
    TEST_SCAN("A (\x80)\n", "!-171L6:C0+1|E6:-6+0|");
    TEST_SCAN("A ,1\n", "!-102L5:C0+1|E5:-5+0|");
    TEST_SCAN("A\"B\";A,1;A&\n", "!-111S5:C0+1|!-101S9:C5+1|!-101L12:C9+1|E12:-12+0|");
    TEST_SCAN("A:5;*5;A:\"B\"\n", "!-101S4:IC0+2|!-101S7:IM4+1|!-101L13:IC7+2|E13:-13+0|");
    TEST_SCAN("A #B012;A #Q18;A #H1FG;A #B01 2\n", "!-121S8:C0+1|!-121S15:C8+1|!-121S23:C15+1| BIN27+2!-103L32:C23+1|E32:-32+0|");
    TEST_SCAN("A 1 2\n", " DEC2+1!-103L6:C0+1|E6:-6+0|");
    TEST_SCAN("A 1;;B 2\n", " DEC2+1S4:C0+1|!-102S5:-4+0| DEC7+1L9:C5+1|E9:-9+0|");
    TEST_SCAN(";\n", "!-102S1:-0+0|!-102L2:-1+0|E2:-2+0|");
    TEST_SCAN(" \t\n", "L3:-2+0|E3:-3+0|");
    TEST_SCAN("A;", "S2:C0+1|!-102E2:-2+0|");
    TEST_SCAN(" A; \n", "S3:C1+1|!-102L5:-4+0|E5:-5+0|");
    TEST_SCAN("A;\r\n", "S2:C0+1|!-102L4:-3+0|E4:-4+0|");
    TEST_SCAN("\n", "L1:-0+0|E1:-1+0|");
    TEST_SCAN("[ x;", "!-101S4:-0+0|!-102E4:-4+0|");
    TEST_SCAN("[ x", "!-101E3:-0+0|");
    TEST_SCAN("]]\n", "!-101L3:-0+0|E3:-3+0|");
    TEST_SCAN(":*IDN?;\n", "!-101S7:IC0+1|!-102L8:-7+0|E8:-8+0|");
    TEST_SCAN("[\r\n", "!-101L3:-0+0|E3:-3+0|");
}

static void testScannerNoRewind(void) {
    TEST_SCAN_NOREWIND("A \"a\xff;B 1\n", "!-151S6:C0+1| DEC8+1L10:C6+1|E10:-10+0|");
    TEST_SCAN_NOREWIND("A \"a;b\xff;C\n", "!-151S8:C0+1|L10:C8+1|E10:-10+0|");
    TEST_SCAN_NOREWIND("A \"a;b", "!-151E6:C0+1|");
}

static void testScannerPrefix(void) {
    scpi_scanner_t s;
    scpi_scan_unit_t u;
    scpi_scan_event_t ev;
    const char in[] = "A 1;";
    size_t i;
    int units = 0;

    /* the scanner reports nothing until the unit is complete */
    scpiScan_Init(&s, &u, 0);
    for (i = 1; i < sizeof(in) - 1; i++) {
        do {
            scpiScan_Run(&s, &u, in, i, FALSE, TRUE, &ev);
            CU_ASSERT_NOT_EQUAL(ev.type, SCPI_SCAN_UNIT);
        } while (ev.type != SCPI_SCAN_NONE);
    }
    do {
        scpiScan_Run(&s, &u, in, sizeof(in) - 1, FALSE, TRUE, &ev);
        units += ev.type == SCPI_SCAN_UNIT;
    } while (ev.type != SCPI_SCAN_NONE);
    CU_ASSERT_EQUAL(units, 1);
    CU_ASSERT_EQUAL(s.pos, 4);
}

int main() {
    unsigned int result;
    CU_pSuite pSuite = NULL;

    if (CUE_SUCCESS != CU_initialize_registry())
        return CU_get_error();

    pSuite = CU_add_suite("Scanner", init_suite, clean_suite);
    if (NULL == pSuite) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    if ((NULL == CU_add_test(pSuite, "Scanner", testScanner))
            || (NULL == CU_add_test(pSuite, "ScannerNoRewind", testScannerNoRewind))
            || (NULL == CU_add_test(pSuite, "ScannerPrefix", testScannerPrefix))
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
