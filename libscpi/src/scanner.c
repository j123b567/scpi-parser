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

/**
 * @file   scanner.c
 *
 * @brief  Incremental scanner of program messages
 *
 * This is the Parser of IEEE 488.2 6.1.6, named scanner to tell it from
 * parser.c, which executes the units it reports.
 *
 * A byte-wise state machine for the syntax in doc/scpi.abnf. Each step
 * either consumes the byte or changes the state and takes the same byte
 * again. A rejected element makes the rest of the unit invalid
 * up to the next ';' or NL (IEEE 488.2 6.1.6.1.1); every such place reports
 * -101 Invalid character and notes the more exact error.
 */

#include <ctype.h>

#include "scanner_private.h"

enum _scpi_scan_state_t {
    S_UNIT_DONE,
    S_UNIT_DONE_SEMICOLON,
    S_UNIT_START,
    S_UNIT_NEXT,
    /* 7.6 program header */
    S_H_STAR,
    S_H_STAR_MNEMONIC,
    S_H_MNEMONIC,
    S_H_COLON,
    S_H_AFTER,
    /* 7.7 program data */
    S_DATA_FIRST,
    S_DATA_NEXT,
    S_HASH,
    S_NONDEC_PREFIX,
    S_NONDEC_DIGITS,
    S_CHARACTER,
    S_NUM_SIGN,
    S_NUM_DOT,
    S_NUM_INT,
    S_NUM_FRAC,
    S_NUM_WS,
    S_NUM_E,
    S_NUM_E_WS,
    S_NUM_E_SIGN,
    S_NUM_E_MINUS,
    S_NUM_E_DIGITS,
    S_NUM_POST,
    S_SUFFIX_SLASH,
    S_SUFFIX_ALPHA, /* after a letter, '/' or '.' */
    S_SUFFIX_MINUS,
    S_SUFFIX_DIGIT,
    S_STRING,
    S_STRING_QUOTE,
    S_BLOCK_DIGITS,
    S_BLOCK_DATA,
    S_EXPRESSION,
    S_POST_ELEMENT,
    S_INVALID
};

/* 488.2 7.4.1.2, same as isWhiteSpace, but inlined */
static int isWs(int c) {
    return (c >= 0) && (c <= 0x20) && (c != '\n');
}

static int isAlpha(int c) {
    return (unsigned) ((c | 0x20) - 'a') < 26;
}

static int isDigit(int c) {
    return (c >= '0') && (c <= '9');
}

static int isMnemonicChar(int c) {
    return isAlpha(c) || isDigit(c) || (c == '_');
}

static int isNondecimalDigit(int c, char base) {
    switch (base) {
        case 'H':
            return isDigit(c) || ((unsigned) ((c | 0x20) - 'a') < 6);
        case 'Q':
            return (c >= '0') && (c <= '7');
        default:
            return (c == '0') || (c == '1');
    }
}

/* IEEE 488.2 7.7.7.2 */
static int isExpressionChar(int c) {
    return (c >= 0x20) && (c <= 0x7e) && (c != '"') && (c != '#')
            && (c != '\'') && (c != '(') && (c != ')') && (c != ';');
}

static void resetUnit(scpi_scanner_t * s, scpi_scan_unit_t * u) {
    s->state = S_UNIT_START;
    if (u) {
        u->header_type = SCPI_TOKEN_UNKNOWN;
        u->header_start = s->pos;
        u->header_len = 0;
        u->data_start = s->pos;
        u->elements = 0;
    }
}

/**
 * Start scanning of a program message unit
 * @param s scanner
 * @param u the unit, or NULL to read elements only
 * @param pos offset of the first byte of the unit
 */
void scpiScan_Init(scpi_scanner_t * s, scpi_scan_unit_t * u, size_t pos) {
    s->pos = pos;
    resetUnit(s, u);
}

/**
 * Start scanning of program data, after the program header separator
 * @param s scanner
 * @param u the unit, or NULL to read elements only
 * @param pos offset of the first byte of the data
 */
void scpiScan_InitData(scpi_scanner_t * s, scpi_scan_unit_t * u, size_t pos) {
    scpiScan_Init(s, u, pos);
    s->state = S_DATA_FIRST;
}

static void header(scpi_scanner_t * s, scpi_scan_unit_t * u, scpi_token_type_t type, size_t end) {
    if (u) {
        u->header_type = (uint8_t) type;
        u->header_len = end - u->header_start;
    }
    s->state = S_H_AFTER;
}

static void element(scpi_scanner_t * s, scpi_scan_unit_t * u, scpi_token_type_t type, size_t start, size_t end, scpi_scan_event_t * ev) {
    /* data start at the first byte of the first element, not of its token */
    if (u) {
        if (u->elements == 0) {
            u->data_start = s->element_start;
        }
        u->elements++;
    }
    s->element_type = (uint8_t) type;
    s->element_start = start;
    s->element_end = end;
    s->state = S_POST_ELEMENT;
    ev->type = SCPI_SCAN_ELEMENT;
}

static void unitEnd(scpi_scanner_t * s, scpi_scan_unit_t * u, message_termination_t term, size_t end, scpi_scan_event_t * ev) {
    ev->type = SCPI_SCAN_UNIT;
    ev->termination = term;
    ev->valid = (s->state != S_INVALID) ? TRUE : FALSE;
    if (u) {
        if (u->elements == 0) {
            u->data_start = end;
        }
    }
    s->state = (term == SCPI_MESSAGE_TERMINATION_SEMICOLON) ? S_UNIT_DONE_SEMICOLON : S_UNIT_DONE;
}

static message_termination_t termination(int c) {
    if (c == '\n') {
        return SCPI_MESSAGE_TERMINATION_NL;
    } else if (c == ';') {
        return SCPI_MESSAGE_TERMINATION_SEMICOLON;
    } else {
        return SCPI_MESSAGE_TERMINATION_END;
    }
}

static int isTerminator(int c) {
    return (c == '\n') || (c == ';') || (c == SCPI_SCAN_EOF);
}

/* the current element is rejected, rest of the unit is discarded */
static scpi_bool_t reject(scpi_scanner_t * s) {
    s->state = S_INVALID;
    return FALSE;
}

/* data element is complete, c belongs to the next state */
static scpi_bool_t elementEnd(scpi_scanner_t * s, scpi_scan_unit_t * u, scpi_token_type_t type, scpi_scan_event_t * ev) {
    element(s, u, type, s->element_start, s->element_end, ev);
    return FALSE;
}

static scpi_bool_t startElement(scpi_scanner_t * s, int c, size_t start) {
    s->element_start = start;
    if (c == '#') {
        s->state = S_HASH;
    } else if (isAlpha(c)) {
        s->state = S_CHARACTER;
    } else if (isDigit(c)) {
        s->state = S_NUM_INT;
    } else if ((c == '+') || (c == '-')) {
        s->state = S_NUM_SIGN;
    } else if (c == '.') {
        s->state = S_NUM_DOT;
    } else if ((c == '"') || (c == '\'')) {
        s->quote = (char) c;
        s->state = S_STRING;
    } else if (c == '(') {
        s->state = S_EXPRESSION;
    } else {
        return FALSE;
    }
    return TRUE;
}

/* number without exponent and suffix is complete */
static scpi_bool_t numberEnd(scpi_scanner_t * s) {
    s->state = S_NUM_POST;
    return FALSE;
}

static scpi_bool_t suffixChar(scpi_scanner_t * s, uint8_t state, size_t pos) {
    s->element_end = pos + 1;
    s->state = state;
    return TRUE;
}

static scpi_bool_t suffixEnd(scpi_scanner_t * s, scpi_scan_unit_t * u, scpi_scan_event_t * ev) {
    return elementEnd(s, u, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX, ev);
}

static scpi_bool_t stringFailed(scpi_scanner_t * s, scpi_bool_t rewind, scpi_scan_event_t * ev) {
    s->state = S_INVALID;
    if (rewind) {
        /* bytes after the opening quote are no string data */
        s->pos = s->element_start + 1;
        ev->type = SCPI_SCAN_REWIND;
        return TRUE;
    }
    return FALSE;
}

static scpi_bool_t step(scpi_scanner_t * s, scpi_scan_unit_t * u, int c, size_t pos, scpi_bool_t rewind, scpi_scan_event_t * ev) {
    switch (s->state) {
        case S_UNIT_DONE:
            resetUnit(s, u);
            return FALSE;

        case S_UNIT_DONE_SEMICOLON:
            resetUnit(s, u);
            s->state = S_UNIT_NEXT;
            return FALSE;

        case S_UNIT_START:
        case S_UNIT_NEXT:
            if (u) {
                u->header_start = pos;
            }
            if (isWs(c)) {
                return TRUE;
            } else if (isTerminator(c)) {
                /* 488.2 7.3.2 Fig 7-2: a message may be empty, but ';' only
                 * separates two units */
                if ((c == ';') || (s->state == S_UNIT_NEXT)) {
                    /* TODO -102 Syntax error */
                    s->state = S_INVALID;
                }
                unitEnd(s, u, termination(c), pos, ev);
                return TRUE;
            } else if (c == '*') {
                s->state = S_H_STAR;
            } else if (c == ':') {
                s->state = S_H_COLON;
            } else if (isAlpha(c)) {
                s->state = S_H_MNEMONIC;
            } else {
                /* TODO -102 Syntax error, 488.2 7.6.1.2 */
                s->state = S_INVALID;
            }
            return TRUE;

        case S_H_STAR:
            if (isAlpha(c)) {
                s->state = S_H_STAR_MNEMONIC;
                return TRUE;
            }
            header(s, u, SCPI_TOKEN_INCOMPLETE_COMMON_PROGRAM_HEADER, pos);
            return FALSE;

        case S_H_STAR_MNEMONIC:
            if (isMnemonicChar(c)) {
                return TRUE;
            } else if (c == '?') {
                header(s, u, SCPI_TOKEN_COMMON_QUERY_PROGRAM_HEADER, pos + 1);
                return TRUE;
            }
            header(s, u, SCPI_TOKEN_COMMON_PROGRAM_HEADER, pos);
            return FALSE;

        case S_H_MNEMONIC:
            if (isMnemonicChar(c)) {
                return TRUE;
            } else if (c == ':') {
                s->state = S_H_COLON;
                return TRUE;
            } else if (c == '?') {
                header(s, u, SCPI_TOKEN_COMPOUND_QUERY_PROGRAM_HEADER, pos + 1);
                return TRUE;
            }
            header(s, u, SCPI_TOKEN_COMPOUND_PROGRAM_HEADER, pos);
            return FALSE;

        case S_H_COLON:
            if (isAlpha(c)) {
                s->state = S_H_MNEMONIC;
                return TRUE;
            }
            header(s, u, SCPI_TOKEN_INCOMPLETE_COMPOUND_PROGRAM_HEADER, pos);
            return FALSE;

        case S_H_AFTER:
            if (isWs(c)) {
                s->state = S_DATA_FIRST;
                return TRUE;
            } else if (isTerminator(c)) {
                unitEnd(s, u, termination(c), pos, ev);
                return TRUE;
            }
            /* TODO -111 Header separator error, 488.2 7.4.3 */
            s->state = S_INVALID;
            return TRUE;

        case S_DATA_FIRST:
        case S_DATA_NEXT:
            if (isWs(c)) {
                return TRUE;
            } else if (startElement(s, c, pos)) {
                return TRUE;
            } else if ((s->state == S_DATA_FIRST) && isTerminator(c)) {
                unitEnd(s, u, termination(c), pos, ev);
                return TRUE;
            }
            /* TODO -102 Syntax error (data expected), 488.2 7.4.2 */
            return reject(s);

        case S_HASH:
            if ((c == 'H') || (c == 'h') || (c == 'Q') || (c == 'q') || (c == 'B') || (c == 'b')) {
                s->quote = (char) toupper(c);
                s->state = S_NONDEC_PREFIX;
                return TRUE;
            } else if ((c >= '1') && (c <= '9')) {
                s->digits = (uint8_t) (c - '0');
                s->length = 0;
                s->state = S_BLOCK_DIGITS;
                return TRUE;
            }
            /* the indefinite block "#0" needs END with its last byte, see doc/scpi.abnf */
            /* TODO -102 Syntax error (block or nondecimal data), 488.2 7.7.4, 7.7.6 */
            return reject(s);

        case S_NONDEC_PREFIX:
            if (isNondecimalDigit(c, s->quote)) {
                s->state = S_NONDEC_DIGITS;
                return TRUE;
            }
            /* TODO -102 Syntax error (digit expected), 488.2 7.7.4.2 */
            return reject(s);

        case S_NONDEC_DIGITS:
            if (isNondecimalDigit(c, s->quote)) {
                return TRUE;
            }
            element(s, u, s->quote == 'H' ? SCPI_TOKEN_HEXNUM : (s->quote == 'Q' ? SCPI_TOKEN_OCTNUM : SCPI_TOKEN_BINNUM),
                    s->element_start + 2, pos, ev);
            return FALSE;

        case S_CHARACTER:
            if (isMnemonicChar(c)) {
                return TRUE;
            }
            element(s, u, SCPI_TOKEN_PROGRAM_MNEMONIC, s->element_start, pos, ev);
            return FALSE;

        case S_NUM_SIGN:
            if (isDigit(c)) {
                s->state = S_NUM_INT;
                return TRUE;
            } else if (c == '.') {
                s->state = S_NUM_DOT;
                return TRUE;
            }
            /* TODO -102 Syntax error (digit expected), 488.2 7.7.2.2 */
            return reject(s);

        case S_NUM_DOT:
            if (isDigit(c)) {
                s->state = S_NUM_FRAC;
                return TRUE;
            }
            /* TODO -102 Syntax error (digit expected), 488.2 7.7.2.2 */
            return reject(s);

        case S_NUM_INT:
            if (isDigit(c)) {
                return TRUE;
            } else if (c == '.') {
                s->state = S_NUM_FRAC;
                return TRUE;
            }
            s->element_end = pos;
            s->state = S_NUM_WS;
            return FALSE;

        case S_NUM_FRAC:
            if (isDigit(c)) {
                return TRUE;
            }
            s->element_end = pos;
            s->state = S_NUM_WS;
            return FALSE;

        case S_NUM_WS:
            if (isWs(c)) {
                return TRUE;
            } else if ((c == 'E') || (c == 'e')) {
                /* end of the suffix "E" if no exponent follows */
                s->element_end = pos + 1;
                s->state = S_NUM_E;
                return TRUE;
            }
            return numberEnd(s);

        case S_NUM_E:
            if (isWs(c)) {
                s->state = S_NUM_E_WS;
                return TRUE;
            } else if (c == '+') {
                s->state = S_NUM_E_SIGN;
                return TRUE;
            } else if (c == '-') {
                s->element_end = pos + 1;
                s->state = S_NUM_E_MINUS;
                return TRUE;
            } else if (isDigit(c)) {
                s->state = S_NUM_E_DIGITS;
                return TRUE;
            }
            /* no exponent: the E starts a suffix */
            s->state = S_SUFFIX_ALPHA;
            return FALSE;

        case S_NUM_E_WS:
            if (isWs(c)) {
                return TRUE;
            } else if ((c == '+') || (c == '-')) {
                s->state = S_NUM_E_SIGN;
                return TRUE;
            } else if (isDigit(c)) {
                s->state = S_NUM_E_DIGITS;
                return TRUE;
            }
            /* no exponent: suffix E, then white space */
            return suffixEnd(s, u, ev);

        case S_NUM_E_MINUS:
            if (isDigit(c)) {
                s->state = S_NUM_E_DIGITS;
                return TRUE;
            }
            /* no exponent: suffix "E-" */
            s->state = S_SUFFIX_MINUS;
            return FALSE;

        case S_NUM_E_SIGN:
            if (isDigit(c)) {
                s->state = S_NUM_E_DIGITS;
                return TRUE;
            }
            /* no exponent: suffix E, then a sign that cannot follow it */
            /* TODO -102 Syntax error (digit expected), 488.2 7.7.2.2 */
            return reject(s);

        case S_NUM_E_DIGITS:
            if (isDigit(c)) {
                return TRUE;
            }
            s->element_end = pos;
            return numberEnd(s);

        case S_NUM_POST:
            if (isWs(c)) {
                return TRUE;
            } else if (c == '/') {
                return suffixChar(s, S_SUFFIX_SLASH, pos);
            } else if (isAlpha(c)) {
                return suffixChar(s, S_SUFFIX_ALPHA, pos);
            }
            return elementEnd(s, u, SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA, ev);

        case S_SUFFIX_SLASH:
            if (isAlpha(c)) {
                return suffixChar(s, S_SUFFIX_ALPHA, pos);
            }
            return suffixEnd(s, u, ev);

        case S_SUFFIX_ALPHA:
        case S_SUFFIX_MINUS:
        case S_SUFFIX_DIGIT:
            if ((c == '/') || (c == '.')) {
                return suffixChar(s, S_SUFFIX_ALPHA, pos);
            } else if ((s->state != S_SUFFIX_DIGIT) && isDigit(c)) {
                return suffixChar(s, S_SUFFIX_DIGIT, pos);
            } else if ((s->state == S_SUFFIX_ALPHA) && isAlpha(c)) {
                return suffixChar(s, S_SUFFIX_ALPHA, pos);
            } else if ((s->state == S_SUFFIX_ALPHA) && (c == '-')) {
                return suffixChar(s, S_SUFFIX_MINUS, pos);
            }
            return suffixEnd(s, u, ev);

        case S_STRING:
            if (c == s->quote) {
                s->state = S_STRING_QUOTE;
                return TRUE;
            } else if ((c >= 0) && (c <= 0x7f)) {
                return TRUE;
            }
            /* TODO -151 Invalid string data, 488.2 7.7.5.2 */
            return stringFailed(s, rewind, ev);

        case S_STRING_QUOTE:
            if (c == s->quote) {
                s->state = S_STRING;
                return TRUE;
            }
            element(s, u, s->quote == '"' ? SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA : SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA,
                    s->element_start, pos, ev);
            return FALSE;

        case S_BLOCK_DIGITS:
            if (!isDigit(c)) {
                /* TODO -161 Invalid block data, 488.2 7.7.6.2 */
                return reject(s);
            }
            s->length = s->length * 10 + (unsigned long) (c - '0');
            s->digits--;
            if (s->digits > 0) {
                return TRUE;
            }
            if (s->length == 0) {
                element(s, u, SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA, pos + 1, pos + 1, ev);
            } else {
                s->element_end = pos + 1;
                s->state = S_BLOCK_DATA;
            }
            return TRUE;

        case S_BLOCK_DATA:
            if (c == SCPI_SCAN_EOF) {
                /* TODO -161 Invalid block data (incomplete), 488.2 7.7.6.2 */
                return reject(s);
            }
            s->length--;
            if (s->length == 0) {
                element(s, u, SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA, s->element_end, pos + 1, ev);
            }
            return TRUE;

        case S_EXPRESSION:
            if (isExpressionChar(c)) {
                return TRUE;
            } else if (c == ')') {
                element(s, u, SCPI_TOKEN_PROGRAM_EXPRESSION, s->element_start, pos + 1, ev);
                return TRUE;
            }
            /* TODO -171 Invalid expression, 488.2 7.7.7.2 */
            return reject(s);

        case S_POST_ELEMENT:
            if (isWs(c)) {
                return TRUE;
            } else if (c == ',') {
                s->state = S_DATA_NEXT;
                return TRUE;
            } else if (isTerminator(c)) {
                unitEnd(s, u, termination(c), pos, ev);
                return TRUE;
            }
            /* TODO -103 Invalid separator, 488.2 7.4.2 */
            s->state = S_INVALID;
            return TRUE;

        case S_INVALID:
            if (isTerminator(c)) {
                unitEnd(s, u, termination(c), pos, ev);
                return TRUE;
            }
            return TRUE;

        default:
            /* TODO -101 Invalid character */
            return reject(s);
    }
}

/**
 * Scan data from offset scanner->pos until the next event
 *
 * Data already scanned must not change. On SCPI_SCAN_REWIND the scan
 * continues from the new scanner->pos.
 *
 * @param s scanner
 * @param u the unit, or NULL to read elements of complete data (end TRUE)
 * @param data
 * @param len length of data
 * @param end data are followed by END
 * @param rewind input can be scanned again from an earlier offset
 * @param ev the event, SCPI_SCAN_NONE if all data were consumed without one
 */
void scpiScan_Run(scpi_scanner_t * s, scpi_scan_unit_t * u, const char * data, size_t len, scpi_bool_t end, scpi_bool_t rewind, scpi_scan_event_t * ev) {
    size_t pos = s->pos;
    int c;
    scpi_bool_t consumed;

    ev->type = SCPI_SCAN_NONE;
    for (;;) {
        /* skip bytes that only continue the element; no step enters these
         * states without consuming a byte, so the skipped bytes are raw */
        switch (s->state) {
            case S_STRING:
                while ((pos < len) && (data[pos] != s->quote) && ((unsigned char) data[pos] <= 0x7f)) {
                    pos++;
                }
                break;
            case S_BLOCK_DATA:
                /* the last byte completes the element */
                if (len - pos < s->length) {
                    s->length -= len - pos;
                    pos = len;
                } else {
                    pos += s->length - 1;
                    s->length = 1;
                }
                break;
            case S_EXPRESSION:
                while ((pos < len) && isExpressionChar((unsigned char) data[pos])) {
                    pos++;
                }
                break;
            case S_H_STAR_MNEMONIC:
            case S_H_MNEMONIC:
            case S_CHARACTER:
                while ((pos < len) && isMnemonicChar((unsigned char) data[pos])) {
                    pos++;
                }
                break;
            default:
                break;
        }

        if (pos < len) {
            c = (unsigned char) data[pos];
        } else if (end) {
            c = SCPI_SCAN_EOF;
        } else {
            s->pos = pos;
            return;
        }

        /* step is called only here, so the compiler can inline it */
        do {
            consumed = step(s, u, c, pos, rewind, ev);
        } while (!consumed && (ev->type == SCPI_SCAN_NONE));

        if (ev->type == SCPI_SCAN_REWIND) {
            return;
        }
        if (consumed && (c != SCPI_SCAN_EOF)) {
            pos++;
        }
        if (ev->type != SCPI_SCAN_NONE) {
            s->pos = pos;
            return;
        }
    }
}

/**
 * Scan one program data element at the beginning of data, e.g. a number in
 * an expression. The element ends at the first byte that cannot continue it.
 * Leading white space is skipped, so the element may start after data.
 * @param data
 * @param len length of data
 * @param token the element, type SCPI_TOKEN_UNKNOWN if there is none
 */
void scpiScan_Element(char * data, size_t len, scpi_token_t * token) {
    scpi_scanner_t s;
    scpi_scan_event_t ev;

    scpiScan_InitData(&s, NULL, 0);
    do {
        scpiScan_Run(&s, NULL, data, len, TRUE, FALSE, &ev);
    } while ((ev.type != SCPI_SCAN_ELEMENT) && (ev.type != SCPI_SCAN_UNIT) && (s.state != S_INVALID));

    if (ev.type == SCPI_SCAN_ELEMENT) {
        token->type = (scpi_token_type_t) s.element_type;
        token->ptr = data + s.element_start;
        token->len = (int) (s.element_end - s.element_start);
    } else {
        token->type = SCPI_TOKEN_UNKNOWN;
        token->ptr = data;
        token->len = 0;
    }
}
