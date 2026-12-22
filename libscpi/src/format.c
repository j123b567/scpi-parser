/*-
 * BSD 2-Clause License
 *
 * Copyright (c) 2012-2026, Jan Breuer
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
 * @file   format.c
 *
 * @brief  FORMat subsystem, SCPI-99 Vol. 2 chapter 9
 */

#include <limits.h>
#include <math.h>
#include <string.h>
#include "scpi/parser.h"
#include "scpi/format.h"
#include "scpi/error.h"
#include "parser_private.h"
#include "utils_private.h"

/* PACKed is device dependent */
static const scpi_choice_def_t format_types[] = {
    {"ASCii", SCPI_DATA_ASCII},
    {"INTeger", SCPI_DATA_INTEGER},
    {"UINTeger", SCPI_DATA_UINTEGER},
    {"REAL", SCPI_DATA_REAL},
    {"HEXadecimal", SCPI_DATA_HEXADECIMAL},
    {"OCTal", SCPI_DATA_OCTAL},
    {"BINary", SCPI_DATA_BINARY},
    SCPI_CHOICE_LIST_END
};

static const scpi_choice_def_t format_borders[] = {
    {"NORMal", SCPI_FORMAT_NORMAL},
    {"SWAPped", SCPI_FORMAT_SWAPPED},
    SCPI_CHOICE_LIST_END
};

/* a number of any type of array */
struct _item_t {
    /* SCPI_DATA_INTEGER, SCPI_DATA_UINTEGER or SCPI_DATA_REAL */
    scpi_data_type_t type;
    double real;
    /* two's complement if type is SCPI_DATA_INTEGER */
    uint64_t integer;
};
typedef struct _item_t item_t;

static void loadItem(item_t * item, const void * data, scpi_data_type_t type, size_t size) {
    scpi_bool_t sign = type == SCPI_DATA_INTEGER;

    item->type = type;
    if (type == SCPI_DATA_REAL) {
        if (size == sizeof (float)) {
            float val;
            memcpy(&val, data, sizeof (val));
            item->real = val;
        } else {
            memcpy(&item->real, data, sizeof (item->real));
        }
    } else if (size == 1) {
        uint8_t val;
        memcpy(&val, data, sizeof (val));
        item->integer = sign ? (uint64_t) (int8_t) val : val;
    } else if (size == 2) {
        uint16_t val;
        memcpy(&val, data, sizeof (val));
        item->integer = sign ? (uint64_t) (int16_t) val : val;
    } else if (size == 4) {
        uint32_t val;
        memcpy(&val, data, sizeof (val));
        item->integer = sign ? (uint64_t) (int32_t) val : val;
    } else {
        memcpy(&item->integer, data, sizeof (item->integer));
    }
}

static void storeItem(const item_t * item, void * data, size_t size) {
    if (item->type == SCPI_DATA_REAL) {
        if (size == sizeof (float)) {
            float val = doubleToFloat(item->real);
            memcpy(data, &val, sizeof (val));
        } else {
            memcpy(data, &item->real, sizeof (item->real));
        }
    } else if (size == 1) {
        uint8_t val = (uint8_t) item->integer;
        memcpy(data, &val, sizeof (val));
    } else if (size == 2) {
        uint16_t val = (uint16_t) item->integer;
        memcpy(data, &val, sizeof (val));
    } else if (size == 4) {
        uint32_t val = (uint32_t) item->integer;
        memcpy(data, &val, sizeof (val));
    } else {
        memcpy(data, &item->integer, sizeof (item->integer));
    }
}

/**
 * Convert item to another type, real numbers are rounded to nearest integer,
 * half away from zero
 * @param item
 * @param type
 * @param size size of the type
 * @return FALSE if the number is out of range of the type. The result is the
 *         nearest value of the type then, or infinity if the type is
 *         SCPI_DATA_REAL. NaN is above all integers as 9.91E+37.
 */
static scpi_bool_t convertItem(item_t * item, scpi_data_type_t type, size_t size) {
    const uint64_t max = ((uint64_t) -1) >> (64 - 8 * size);
    uint64_t magnitude = item->integer;
    uint64_t limit;
    scpi_bool_t negative = FALSE;
    scpi_bool_t result = TRUE;

    if (type == SCPI_DATA_REAL) {
        if (item->type == SCPI_DATA_INTEGER) {
            item->real = (size == sizeof (float)) ? (float) (int64_t) item->integer : (double) (int64_t) item->integer;
        } else if (item->type == SCPI_DATA_UINTEGER) {
            item->real = (size == sizeof (float)) ? (float) item->integer : (double) item->integer;
        }
        item->type = type;
        return (size != sizeof (float)) || !SCPIDEFINE_isfinite(item->real) || SCPIDEFINE_isfinite(doubleToFloat(item->real));
    }

    if (item->type == SCPI_DATA_REAL) {
        double val = fabs(item->real);
        negative = item->real < 0;
        /* 2^64 */
        if (val < 18446744073709551616.0) {
            magnitude = (uint64_t) val;
            if (val - (double) magnitude >= 0.5) {
                magnitude++;
            }
        } else {
            magnitude = (uint64_t) -1;
            result = FALSE;
        }
    } else if ((item->type == SCPI_DATA_INTEGER) && ((int64_t) item->integer < 0)) {
        negative = TRUE;
        magnitude = 0 - item->integer;
    }

    if (type == SCPI_DATA_INTEGER) {
        limit = (max >> 1) + (negative ? 1 : 0);
    } else {
        limit = negative ? 0 : max;
    }
    if (magnitude > limit) {
        magnitude = limit;
        result = FALSE;
    }
    item->type = type;
    item->integer = negative ? 0 - magnitude : magnitude;
    return result;
}

/**
 * Convert number between types of arrays
 * @param src
 * @param src_type SCPI_DATA_INTEGER, SCPI_DATA_UINTEGER or SCPI_DATA_REAL
 * @param src_size
 * @param dst
 * @param dst_type
 * @param dst_size
 * @return FALSE if the number is out of range, see convertItem
 */
scpi_bool_t convertNumber(const void * src, scpi_data_type_t src_type, size_t src_size, void * dst, scpi_data_type_t dst_type, size_t dst_size) {
    item_t item;
    scpi_bool_t result;

    loadItem(&item, src, src_type, src_size);
    result = convertItem(&item, dst_type, dst_size);
    storeItem(&item, dst, dst_size);
    return result;
}

/**
 * Detect types transferred in arbitrary block
 * @param type
 * @return
 */
scpi_bool_t isBlockType(scpi_data_type_t type) {
    return (type == SCPI_DATA_INTEGER) || (type == SCPI_DATA_UINTEGER) || (type == SCPI_DATA_REAL);
}

static size_t resultBlock(scpi_t * context, const char * array, size_t count, scpi_data_type_t type, size_t item_size) {
    const scpi_data_format_t * format = &context->data_format;
    const size_t size = format->length / 8;
    const size_t swap = (SCPI_GetNativeFormat() == format->border) ? 0 : size - 1;
    char native[8];
    char data[8];
    size_t result;
    size_t i;
    size_t k;

    if ((type == format->type) && (item_size == size)) {
        return produceResultArrayBinary(context, array, count, item_size, format->border);
    }

    if (count > (size_t) -1 / size) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return 0;
    }
    result = SCPI_ResultArbitraryBlockHeader(context, count * size);
    for (i = 0; (i < count) && (context->arbitrary_remaining > 0); i++) {
        convertNumber(array + i * item_size, type, item_size, native, format->type, size);
        for (k = 0; k < size; k++) {
            data[k] = native[k ^ swap];
        }
        result += SCPI_ResultArbitraryBlockData(context, data, size);
    }
    return result;
}

static size_t resultNondecimal(scpi_t * context, item_t * item, size_t item_size) {
    const scpi_data_format_t * format = &context->data_format;
    char digits[64 + 1];
    char buffer[2 + 64];
    size_t len;
    size_t zeros;
    int8_t base;

    if (item->type == SCPI_DATA_REAL) {
        convertItem(item, item->real < 0 ? SCPI_DATA_INTEGER : SCPI_DATA_UINTEGER, 8);
    } else {
        item->integer &= ((uint64_t) -1) >> (64 - 8 * item_size);
    }

    buffer[0] = '#';
    if (format->type == SCPI_DATA_HEXADECIMAL) {
        buffer[1] = 'H';
        base = 16;
    } else if (format->type == SCPI_DATA_OCTAL) {
        buffer[1] = 'Q';
        base = 8;
    } else {
        buffer[1] = 'B';
        base = 2;
    }
    len = UInt64ToStrBaseSign(item->integer, digits, sizeof (digits), base, FALSE);
    zeros = format->length > len ? format->length - len : 0;
    memset(buffer + 2, '0', zeros);
    memcpy(buffer + 2 + zeros, digits, len);
    return SCPI_ResultCharacters(context, buffer, 2 + zeros + len);
}

/**
 * Write array in the format selected by FORMat[:DATA] and FORMat:BORDer
 * @param context
 * @param array
 * @param count
 * @param type SCPI_DATA_INTEGER, SCPI_DATA_UINTEGER or SCPI_DATA_REAL
 * @param item_size
 * @return
 */
size_t resultArraySelected(scpi_t * context, const void * array, size_t count, scpi_data_type_t type, size_t item_size) {
    const scpi_data_format_t * format = &context->data_format;
    size_t result = 0;
    size_t i;
    item_t item;

    if (isBlockType(format->type)) {
        return resultBlock(context, (const char *) array, count, type, item_size);
    }

    for (i = 0; i < count; i++) {
        loadItem(&item, (const char *) array + i * item_size, type, item_size);
        if (format->type != SCPI_DATA_ASCII) {
            result += resultNondecimal(context, &item, item_size);
        } else if (type == SCPI_DATA_INTEGER) {
            result += SCPI_ResultInt64(context, (int64_t) item.integer);
        } else if (type == SCPI_DATA_UINTEGER) {
            result += SCPI_ResultUInt64(context, item.integer);
        } else if (item_size == sizeof (float)) {
            result += SCPI_ResultFloatN(context, (float) item.real, format->length);
        } else {
            result += SCPI_ResultDoubleN(context, item.real, format->length);
        }
    }
    return result;
}

/**
 * Set state after *RST
 * @param context
 */
void formatReset(scpi_t * context) {
    context->data_format.type = SCPI_DATA_ASCII;
    context->data_format.length = 0;
    context->data_format.border = SCPI_FORMAT_NORMAL;
}

/**
 * Check length of the type
 * @param type
 * @param length
 * @return SCPI_ERROR_NO_ERROR if the length is valid
 */
static int16_t checkLength(scpi_data_type_t type, int32_t length) {
    int32_t max;

    switch (type) {
        case SCPI_DATA_INTEGER:
            return (length == 8) || (length == 16) || (length == 32) ? SCPI_ERROR_NO_ERROR : SCPI_ERROR_ILLEGAL_PARAMETER_VALUE;
        case SCPI_DATA_UINTEGER:
            return (length == 8) || (length == 16) || (length == 32) || (length == 64) ? SCPI_ERROR_NO_ERROR : SCPI_ERROR_ILLEGAL_PARAMETER_VALUE;
        case SCPI_DATA_REAL:
            return (length == 32) || (length == (int32_t) (sizeof (double) * CHAR_BIT)) ? SCPI_ERROR_NO_ERROR : SCPI_ERROR_ILLEGAL_PARAMETER_VALUE;
        case SCPI_DATA_HEXADECIMAL:
            max = 16;
            break;
        case SCPI_DATA_OCTAL:
            max = 22;
            break;
        case SCPI_DATA_BINARY:
            max = 64;
            break;
        default:
            max = 17;
            break;
    }
    return (length >= 0) && (length <= max) ? SCPI_ERROR_NO_ERROR : SCPI_ERROR_DATA_OUT_OF_RANGE;
}

/**
 * FORMat[:DATA] <type>[,<length>]
 *
 * Selects format of arrays with SCPI_FORMAT_SELECTED. Length is number of bits
 * of INTeger, UINTeger and REAL, number of significant digits of ASCii and
 * minimum number of digits of HEXadecimal, OCTal and BINary.
 * @param context
 * @return
 */
scpi_result_t SCPI_FormatData(scpi_t * context) {
    int32_t choice;
    int32_t length;
    scpi_data_type_t type;
    int16_t error;

    if (!SCPI_ParamChoice(context, format_types, &choice, TRUE)) {
        return SCPI_RES_ERR;
    }
    type = (scpi_data_type_t) choice;

    if (!SCPI_ParamInt32(context, &length, FALSE)) {
        if (SCPI_ParamErrorOccurred(context)) {
            return SCPI_RES_ERR;
        }
        if (type == SCPI_DATA_REAL) {
            length = sizeof (double) * CHAR_BIT;
        } else {
            length = isBlockType(type) ? 16 : 0;
        }
    }

    error = checkLength(type, length);
    if (error != SCPI_ERROR_NO_ERROR) {
        SCPI_ErrorPush(context, error);
        return SCPI_RES_ERR;
    }

    context->data_format.type = type;
    context->data_format.length = (uint8_t) length;
    return SCPI_RES_OK;
}

/**
 * FORMat[:DATA]?
 * @param context
 * @return
 */
scpi_result_t SCPI_FormatDataQ(scpi_t * context) {
    SCPI_ResultChoice(context, format_types, context->data_format.type);
    SCPI_ResultInt32(context, context->data_format.length);
    return SCPI_RES_OK;
}

/**
 * FORMat:BORDer NORMal|SWAPped
 * @param context
 * @return
 */
scpi_result_t SCPI_FormatBorder(scpi_t * context) {
    int32_t border;

    if (!SCPI_ParamChoice(context, format_borders, &border, TRUE)) {
        return SCPI_RES_ERR;
    }
    context->data_format.border = (scpi_array_format_t) border;
    return SCPI_RES_OK;
}

/**
 * FORMat:BORDer?
 * @param context
 * @return
 */
scpi_result_t SCPI_FormatBorderQ(scpi_t * context) {
    SCPI_ResultChoice(context, format_borders, context->data_format.border);
    return SCPI_RES_OK;
}
