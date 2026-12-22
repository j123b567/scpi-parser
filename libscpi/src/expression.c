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
 * @file   expression.c
 *
 * @brief  Expressions handling
 *
 *
 */

#include "scpi/expression.h"
#include "scpi/error.h"
#include "scpi/parser.h"

#include "scanner_private.h"
#include "utils_private.h"

static scpi_bool_t isEos(lex_state_t * state) {
    return (state->pos >= (state->buffer + state->len)) ? TRUE : FALSE;
}

static void skipWhiteSpace(lex_state_t * state) {
    while (!isEos(state) && isWhiteSpace(state->pos[0])) {
        state->pos++;
    }
}

static scpi_bool_t character(lex_state_t * state, char c) {
    if (!isEos(state) && (state->pos[0] == c)) {
        state->pos++;
        return TRUE;
    }
    return FALSE;
}

/**
 * Parse decimal numeric program data without suffix
 * @param state parser state
 * @param token the number
 * @return TRUE if there is a number at the current position
 */
static scpi_bool_t decimalNumber(lex_state_t * state, scpi_token_t * token) {
    scpiScan_Element(state->pos, (size_t) (state->buffer + state->len - state->pos), token);
    if ((token->type == SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA) && (token->ptr == state->pos)) {
        state->pos += token->len;
        return TRUE;
    }
    return FALSE;
}

/**
 * Parse one range or single value
 * @param state parser state
 * @param isRange return true if parsed expression is range
 * @param valueFrom return parsed value from
 * @param valueTo return parsed value to
 * @return SCPI_EXPR_OK - parsing was succesful
 *         SCPI_EXPR_ERROR - parser error
 *         SCPI_EXPR_NO_MORE - no more data
 */
static scpi_expr_result_t numericRange(lex_state_t * state, scpi_bool_t * isRange, scpi_token_t * valueFrom, scpi_token_t * valueTo) {
    skipWhiteSpace(state);
    if (decimalNumber(state, valueFrom)) {
        skipWhiteSpace(state);
        if (character(state, ':')) {
            *isRange = TRUE;
            skipWhiteSpace(state);
            if (decimalNumber(state, valueTo)) {
                skipWhiteSpace(state);
                return SCPI_EXPR_OK;
            } else {
                return SCPI_EXPR_ERROR;
            }
        } else {
            *isRange = FALSE;
            return SCPI_EXPR_OK;
        }
    }

    return SCPI_EXPR_NO_MORE;
}

/**
 * Parse entry on specified position
 * The whole expression is validated regardless of index
 * @param context scpi context
 * @param param input parameter
 * @param index index of position (start from 0)
 * @param isRange return true if expression at index was range
 * @param valueFrom return value from
 * @param valueTo return value to
 * @return SCPI_EXPR_OK - parsing was succesful
 *         SCPI_EXPR_ERROR - parser error
 *         SCPI_EXPR_NO_MORE - no more data
 * @see SCPI_ExprNumericListEntryInt, SCPI_ExprNumericListEntryDouble
 */
scpi_expr_result_t SCPI_ExprNumericListEntry(scpi_t * context, scpi_parameter_t * param, int index, scpi_bool_t * isRange, scpi_parameter_t * valueFrom, scpi_parameter_t * valueTo) {
    lex_state_t lex;
    int i;
    scpi_expr_result_t res = SCPI_EXPR_OK;
    scpi_bool_t range;
    scpi_token_t from;
    scpi_token_t to;

    if (index < 0 || !isRange || !valueFrom || !valueTo || !param) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return SCPI_EXPR_ERROR;
    }

    if (param->type != SCPI_TOKEN_PROGRAM_EXPRESSION) {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
        return SCPI_EXPR_ERROR;
    }

    lex.buffer = param->ptr + 1;
    lex.pos = lex.buffer;
    lex.len = param->len - 2;

    /* whole expression is checked regardless of index */
    for (i = 0;; i++) {
        if (i == index) {
            res = numericRange(&lex, isRange, valueFrom, valueTo);
        } else {
            res = numericRange(&lex, &range, &from, &to);
        }
        if (res == SCPI_EXPR_NO_MORE && (i > 0 || !isEos(&lex))) {
            res = SCPI_EXPR_ERROR;
        }
        if (res != SCPI_EXPR_OK) {
            break;
        }
        if (!character(&lex, ',')) {
            if (!isEos(&lex)) {
                res = SCPI_EXPR_ERROR;
            } else if (i < index) {
                res = SCPI_EXPR_NO_MORE;
            }
            break;
        }
    }

    if (res == SCPI_EXPR_ERROR) {
        SCPI_ErrorPush(context, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
    }
    return res;
}

/**
 * Parse entry on specified position and convert result to int32_t
 * @param context scpi context
 * @param param input parameter
 * @param index index of position (start from 0)
 * @param isRange return true if expression at index was range
 * @param valueFrom return value from
 * @param valueTo return value to
 * @return SCPI_EXPR_OK - parsing was succesful
 *         SCPI_EXPR_ERROR - parser error
 *         SCPI_EXPR_NO_MORE - no more data
 * @see SCPI_ExprNumericListEntry, SCPI_ExprNumericListEntryDouble
 */
scpi_expr_result_t SCPI_ExprNumericListEntryInt(scpi_t * context, scpi_parameter_t * param, int index, scpi_bool_t * isRange, int32_t * valueFrom, int32_t * valueTo) {
    scpi_expr_result_t res;
    scpi_bool_t range = FALSE;
    scpi_parameter_t paramFrom;
    scpi_parameter_t paramTo;

    res = SCPI_ExprNumericListEntry(context, param, index, &range, &paramFrom, &paramTo);
    if (res == SCPI_EXPR_OK) {
        *isRange = range;
        if (!SCPI_ParamToInt32(context, &paramFrom, valueFrom)
                || (range && !SCPI_ParamToInt32(context, &paramTo, valueTo))) {
            res = SCPI_EXPR_ERROR;
        }
    }

    return res;
}

/**
 * Parse entry on specified position and convert result to double
 * @param context scpi context
 * @param param input parameter
 * @param index index of position (start from 0)
 * @param isRange return true if expression at index was range
 * @param valueFrom return value from
 * @param valueTo return value to
 * @return SCPI_EXPR_OK - parsing was succesful
 *         SCPI_EXPR_ERROR - parser error
 *         SCPI_EXPR_NO_MORE - no more data
 * @see SCPI_ExprNumericListEntry, SCPI_ExprNumericListEntryInt
 */
scpi_expr_result_t SCPI_ExprNumericListEntryDouble(scpi_t * context, scpi_parameter_t * param, int index, scpi_bool_t * isRange, double * valueFrom, double * valueTo) {
    scpi_expr_result_t res;
    scpi_bool_t range = FALSE;
    scpi_parameter_t paramFrom;
    scpi_parameter_t paramTo;

    res = SCPI_ExprNumericListEntry(context, param, index, &range, &paramFrom, &paramTo);
    if (res == SCPI_EXPR_OK) {
        *isRange = range;
        if (!SCPI_ParamToDouble(context, &paramFrom, valueFrom)
                || (range && !SCPI_ParamToDouble(context, &paramTo, valueTo))) {
            res = SCPI_EXPR_ERROR;
        }
    }

    return res;
}

/**
 * Parse one channel_spec e.g. "1!5!8"
 * @param context
 * @param state parser state
 * @param values range values
 * @param length length of values array
 * @param dimensions real number of dimensions
 * @return SCPI_EXPR_OK, SCPI_EXPR_NO_MORE if there is no number (no error pushed),
 *         SCPI_EXPR_ERROR after an error was pushed
 */
static scpi_expr_result_t channelSpec(scpi_t * context, lex_state_t * state, int32_t * values, size_t length, size_t * dimensions) {
    scpi_parameter_t param;
    size_t i = 0;
    skipWhiteSpace(state);
    while (decimalNumber(state, &param)) {
        if (i < length && !SCPI_ParamToInt32(context, &param, &values[i])) {
            return SCPI_EXPR_ERROR;
        }

        skipWhiteSpace(state);
        if (character(state, '!')) {
            i++;
            skipWhiteSpace(state);
        } else {
            *dimensions = i + 1;
            return SCPI_EXPR_OK;
        }
    }

    if (i == 0) {
        return SCPI_EXPR_NO_MORE;
    } else {
        /* there was at least one number followed by !, but after ! was not another number */
        SCPI_ErrorPush(context, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
        return SCPI_EXPR_ERROR;
    }
}

/**
 * Parse channel_range e.g. "1!2:5!6"
 * @param context
 * @param state parser state
 * @param isRange return true if it is range
 * @param valuesFrom return array of values from
 * @param valuesTo return array of values to
 * @param length length of values arrays
 * @param dimensions real number of dimensions
 * @return SCPI_EXPR_OK or SCPI_EXPR_ERROR after an error was pushed
 */
static scpi_expr_result_t channelRange(scpi_t * context, lex_state_t * state, scpi_bool_t * isRange, int32_t * valuesFrom, int32_t * valuesTo, size_t length, size_t * dimensions) {
    scpi_expr_result_t err;
    size_t fromDimensions;
    size_t toDimensions;

    err = channelSpec(context, state, valuesFrom, length, &fromDimensions);
    if (err == SCPI_EXPR_OK) {
        if (character(state, ':')) {
            *isRange = TRUE;
            err = channelSpec(context, state, valuesTo, length, &toDimensions);
            if (err == SCPI_EXPR_ERROR) {
                return SCPI_EXPR_ERROR;
            }
            if ((err == SCPI_EXPR_NO_MORE) || (fromDimensions != toDimensions)) {
                SCPI_ErrorPush(context, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
                return SCPI_EXPR_ERROR;
            }
            *dimensions = fromDimensions;
        } else {
            *isRange = FALSE;
            *dimensions = fromDimensions;
            return SCPI_EXPR_OK;
        }
    } else if (err == SCPI_EXPR_NO_MORE) {
        SCPI_ErrorPush(context, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
        err = SCPI_EXPR_ERROR;
    }

    return err;
}

/**
 * Parse one list entry at specific position e.g. "1!2:5!6"
 * The whole expression is validated regardless of index
 * @param context
 * @param param
 * @param index
 * @param isRange return true if it is range
 * @param valuesFrom return array of values from
 * @param valuesTo return array of values to
 * @param length length of values arrays
 * @param dimensions real number of dimensions
 */
scpi_expr_result_t SCPI_ExprChannelListEntry(scpi_t * context, scpi_parameter_t * param, int index, scpi_bool_t * isRange, int32_t * valuesFrom, int32_t * valuesTo, size_t length, size_t * dimensions) {
    lex_state_t lex;
    int i;
    scpi_expr_result_t res = SCPI_EXPR_OK;
    scpi_bool_t range;
    size_t dims;

    if (index < 0 || !isRange || !param || !dimensions || (length && (!valuesFrom || !valuesTo))) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return SCPI_EXPR_ERROR;
    }

    if (param->type != SCPI_TOKEN_PROGRAM_EXPRESSION) {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
        return SCPI_EXPR_ERROR;
    }

    lex.buffer = param->ptr + 1;
    lex.pos = lex.buffer;
    lex.len = param->len - 2;

    /* detect channel list expression */
    skipWhiteSpace(&lex);
    if (!character(&lex, '@')) {
        SCPI_ErrorPush(context, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
        return SCPI_EXPR_ERROR;
    }

    /* whole expression is checked regardless of index */
    for (i = 0;; i++) {
        if (i == index) {
            res = channelRange(context, &lex, isRange, valuesFrom, valuesTo, length, dimensions);
        } else {
            res = channelRange(context, &lex, &range, NULL, NULL, 0, &dims);
        }
        if (res != SCPI_EXPR_OK) {
            break;
        }
        if (!character(&lex, ',')) {
            if (!isEos(&lex)) {
                SCPI_ErrorPush(context, SCPI_ERROR_EXPRESSION_PARSING_ERROR);
                res = SCPI_EXPR_ERROR;
            } else if (i < index) {
                res = SCPI_EXPR_NO_MORE;
            }
            break;
        }
    }

    return res;
}
