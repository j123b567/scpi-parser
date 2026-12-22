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
 * @file   scpi_parser.c
 * @date   Thu Nov 15 10:58:45 UTC 2012
 *
 * @brief  SCPI parser implementation
 *
 *
 */

#include <ctype.h>
#include <string.h>

#include "scpi/config.h"
#include "scpi/parser.h"
#include "parser_private.h"
#include "scanner_private.h"
#include "scpi/error.h"
#include "scpi/constants.h"
#include "scpi/utils.h"

/**
 * Write data to SCPI output
 * @param context
 * @param data
 * @param len - length of data to be written
 * @return number of bytes written
 */
static size_t writeData(scpi_t * context, const char * data, size_t len) {
    if ((len > 0) && (data != NULL)) {
        return context->interface->write(context, data, len);
    } else {
        return 0;
    }
}

/**
 * Flush data to SCPI output
 * @param context
 * @return
 */
static int flushData(scpi_t * context) {
    if (context && context->interface && context->interface->flush) {
        return context->interface->flush(context);
    } else {
        return SCPI_RES_OK;
    }
}

/**
 * Write result delimiter to output, or response message unit separator
 * before the first result of a query that is not the first one
 * @param context
 * @return number of bytes written
 */
static size_t writeDelimiter(scpi_t * context) {
    scpi_output_state_t state = context->output_state;

    if (context->arbitrary_remaining > 0) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return 0;
    }

    context->output_state = SCPI_OUTPUT_UNIT;
    if (state == SCPI_OUTPUT_UNIT) {
        return writeData(context, ",", 1);
    } else if (state == SCPI_OUTPUT_MESSAGE) {
        return writeData(context, ";", 1);
    } else {
        return 0;
    }
}

/**
 * Conditionaly write "New Line"
 * @param context
 * @return number of characters written
 */
static size_t writeNewLine(scpi_t * context) {
    if (context->output_state != SCPI_OUTPUT_NONE) {
        size_t len;
#ifndef SCPI_LINE_ENDING
#error no termination character defined
#endif
        len = writeData(context, SCPI_LINE_ENDING, strlen(SCPI_LINE_ENDING));
        flushData(context);
        return len;
    } else {
        return 0;
    }
}

#if USE_COMMAND_PARAMS

/**
 * Check number of parameters of the current command, push error if it is wrong
 * @param context
 * @return TRUE if the command can be executed
 */
static scpi_bool_t checkParams(scpi_t * context) {
    uint16_t params = context->param_list.cmd->params;
    int count = context->param_list.elements;
    int max = params & 0xFF;

    if (params == 0) {
        return TRUE;
    }
    if (!(params & 0x8000)) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
    } else if (count < ((params >> 8) & 0x7F)) {
        SCPI_ErrorPush(context, SCPI_ERROR_MISSING_PARAMETER);
    } else if ((count > max) && (max != 0xFF)) {
        SCPI_ErrorPush(context, SCPI_ERROR_PARAMETER_NOT_ALLOWED);
    } else {
        return TRUE;
    }
    return FALSE;
}
#endif /* USE_COMMAND_PARAMS */

/**
 * Process command
 * @param context
 */
static scpi_bool_t processCommand(scpi_t * context) {
    const scpi_command_t * cmd = context->param_list.cmd;
    scpi_bool_t result = TRUE;

    context->cmd_error = FALSE;
    if (context->output_state == SCPI_OUTPUT_UNIT) {
        context->output_state = SCPI_OUTPUT_MESSAGE;
    }
    context->input_count = 0;
    context->arbitrary_remaining = 0;

#if USE_COMMAND_PARAMS
    if (!checkParams(context)) {
        return FALSE;
    }
#endif

    /* if callback exists - call command callback */
    if (cmd->callback != NULL) {
        if ((cmd->callback(context) != SCPI_RES_OK)) {
            if (!context->cmd_error) {
                SCPI_ErrorPush(context, SCPI_ERROR_EXECUTION_ERROR);
            }
            result = FALSE;
        } else if (context->cmd_error) {
            result = FALSE;
        } else if (context->arbitrary_remaining > 0) {
            SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
            result = FALSE;
        }
    }

    /* set error if command callback did not read all parameters */
    if ((context->input_count < context->param_list.elements) && !context->cmd_error) {
        SCPI_ErrorPush(context, SCPI_ERROR_PARAMETER_NOT_ALLOWED);
        result = FALSE;
    }

    return result;
}

/**
 * Execute one program message unit, or push its error if the scanner rejected it
 * @param context
 * @param prev - header of the previous unit, updated for the next unit
 * @param data - the data the scanner positions are counted from
 * @param scanner - the scanner after the end of the unit
 * @param unit - the unit of the scanner
 * @param result - set to FALSE if there was some error during evaluation
 */
static void parseUnit(scpi_t * context, scpi_token_t * prev, char * data, const scpi_scanner_t * scanner, const scpi_scan_unit_t * unit, scpi_bool_t * result) {
    scpi_bool_t valid = unit->error == SCPI_ERROR_NO_ERROR;
    scpi_param_list_t * list = &context->param_list;
    scpi_token_t header;
    match_result_t match;

    header.type = (scpi_token_type_t) unit->header_type;
    header.ptr = data + unit->header_start;
    header.len = (int) unit->header_len;

    if (!valid) {
        SCPI_ErrorPush(context, unit->error);
        *result = FALSE;
    }

    /* a unit rejected for its data is not executed, but its header sets the path */
    if ((header.len > 0) && (valid
            || (((header.type == SCPI_TOKEN_COMPOUND_PROGRAM_HEADER)
            || (header.type == SCPI_TOKEN_COMPOUND_QUERY_PROGRAM_HEADER))
            && isWhiteSpace(header.ptr[header.len])))) {

        composeCompoundCommand(prev, &header);

        if (valid) {
            list->cmd = NULL;
            match = findCommand(context->cmdlist, &list->cmd, header.ptr, header.len, NULL, 0, 0);
            if (match == MATCH_OK) {

                list->data = data;
                list->end = scanner->pos;
                list->elements = unit->elements;
                scpiScan_InitData(&list->scanner, NULL, unit->data_start);
                list->cmd_raw.data = header.ptr;
                list->cmd_raw.position = 0;
                list->cmd_raw.length = header.len;

                *result &= processCommand(context);
                list->cmd = NULL;
                list->elements = 0;
            } else {
                /* place undefined header with error */
                /* calculate length of errorenous header and trim separators */
                size_t r2 = data + scanner->pos - header.ptr;
                while (r2 > 0 && (header.ptr[r2 - 1] == '\n'
                        || header.ptr[r2 - 1] == ';' || isWhiteSpace(header.ptr[r2 - 1]))) r2--;
                SCPI_ErrorPushEx(context, (match == MATCH_SUFFIX_OUT_OF_RANGE)
                        ? SCPI_ERROR_HEADER_SUFFIX_OUTOFRANGE : SCPI_ERROR_UNDEFINED_HEADER, header.ptr, r2);
                *result = FALSE;
            }
        }
        if (header.ptr[0] != '*') {
            *prev = header;
        }
    }
}

/**
 * Finish the response to a program message
 * @param context
 */
static void messageEnd(scpi_t * context) {
    /* conditionally write new line */
    writeNewLine(context);
    context->output_state = SCPI_OUTPUT_NONE;
}

/**
 * Parse and execute all program message units of complete input
 * @param context
 * @param data - complete input, ended by END
 * @param len - command line length
 * @return FALSE if there was some error during evaluation of commands
 */
scpi_bool_t SCPI_Parse(scpi_t * context, char * data, int len) {
    scpi_bool_t result = TRUE;
    scpi_token_t cmd_prev = {SCPI_TOKEN_UNKNOWN, NULL, 0};
    scpi_scanner_t scanner;
    scpi_scan_unit_t unit;
    scpi_scan_event_t ev;

    if (context == NULL || len < 0) {
        return FALSE;
    }

    context->output_state = SCPI_OUTPUT_NONE;

    scpiScan_Init(&scanner, &unit, 0);
    do {
        scpiScan_Run(&scanner, &unit, data, (size_t) len, TRUE, TRUE, &ev);
        if (ev.type == SCPI_SCAN_UNIT) {
            parseUnit(context, &cmd_prev, data, &scanner, &unit, &result);
            if (ev.termination != SCPI_MESSAGE_TERMINATION_SEMICOLON) {
                /* IEEE 488.2 7.6.1.5: a message starts with no header path */
                cmd_prev.ptr = NULL;
                cmd_prev.len = 0;
                messageEnd(context);
            }
        }
    } while ((ev.type != SCPI_SCAN_UNIT) || (ev.termination != SCPI_MESSAGE_TERMINATION_END));

    return result;
}

/**
 * Initialize SCPI context structure
 * An already used context must be cleared by SCPI_ErrorClear first,
 * to free device dependent error information
 * @param context
 * @param commands
 * @param interface
 * @param units
 * @param idn1
 * @param idn2
 * @param idn3
 * @param idn4
 * @param input_buffer
 * @param input_buffer_length
 * @param error_queue_data
 * @param error_queue_size at least 2 (SCPI-99 Vol.2 21.8.1)
 */
void SCPI_Init(scpi_t * context,
        const scpi_command_t * commands,
        scpi_interface_t * interface,
        const scpi_unit_def_t * units,
        const char * idn1, const char * idn2, const char * idn3, const char * idn4,
        char * input_buffer, size_t input_buffer_length,
        scpi_error_t * error_queue_data, int16_t error_queue_size) {
    memset(context, 0, sizeof (*context));
    context->cmdlist = commands;
    context->interface = interface;
    context->units = units;
    context->idn[0] = idn1;
    context->idn[1] = idn2;
    context->idn[2] = idn3;
    context->idn[3] = idn4;
    context->buffer.data = input_buffer;
    context->buffer.length = input_buffer_length;
    context->buffer.position = 0;
    formatReset(context);
    SCPI_ErrorInit(context, error_queue_data, error_queue_size);
}

#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE

/**
 * Initialize context's
 * @param context
 * @param data
 * @param len
 * @return
 */
void SCPI_InitHeap(scpi_t * context,
        char * error_info_heap, size_t error_info_heap_length) {
    scpiheap_init(&context->error_info_heap, error_info_heap, error_info_heap_length);
}
#endif

/**
 * Remove all scanned bytes after the header path from the input buffer
 * @param context
 * @param path - length of the header path to keep at the beginning
 */
static void inputRemove(scpi_t * context, size_t path) {
    size_t end = context->scanner.pos;

    if (context->input_action == SCPI_INPUT_STORE) {
        memmove(context->buffer.data + path, context->buffer.data + end, context->buffer.position - end);
        context->buffer.position -= end - path;
    }
    context->scanner.pos = path;
    context->input_path = path;
}

/**
 * Execute a complete program message unit after the header path at the
 * beginning of the input buffer and remove it from the buffer. Keep the path
 * of its header for the next unit of the message.
 * @param context
 * @param ev - the unit event of the scanner
 * @return FALSE if the unit was discarded or there was some error during
 * evaluation of commands
 */
static scpi_bool_t inputUnit(scpi_t * context, const scpi_scan_event_t * ev) {
    scpi_bool_t last = ev->termination != SCPI_MESSAGE_TERMINATION_SEMICOLON;
    scpi_bool_t result = FALSE;
    scpi_token_t prev = {SCPI_TOKEN_UNKNOWN, NULL, 0};
    size_t path = 0;

    if (context->input_action == SCPI_INPUT_STORE) {
        result = TRUE;
        prev.ptr = context->buffer.data;
        prev.len = (int) context->input_path;
        parseUnit(context, &prev, context->buffer.data, &context->scanner, &context->scan_unit, &result);
        if (!last) {
            for (path = (size_t) prev.len; (path > 0) && (prev.ptr[path - 1] != ':'); path--) {
            }
            memmove(context->buffer.data, prev.ptr, path);
        }
    }
    inputRemove(context, path);
    if (last) {
        messageEnd(context);
        context->input_action = SCPI_INPUT_STORE;
    }
    return result;
}

/**
 * Process an event of the input scanner
 * @param context
 * @param ev
 * @return FALSE if there was some error during evaluation of commands
 */
static scpi_bool_t inputEvent(scpi_t * context, const scpi_scan_event_t * ev) {
    if (ev->type == SCPI_SCAN_UNIT) {
        if ((ev->termination != SCPI_MESSAGE_TERMINATION_SEMICOLON)
                || (context->input_action == SCPI_INPUT_STORE)) {
            return inputUnit(context, ev);
        }
    }
    return TRUE;
}

/**
 * Scan all bytes of the input buffer not scanned yet
 * @param context
 * @return FALSE if there was some error during evaluation of commands
 */
static scpi_bool_t inputScan(scpi_t * context) {
    scpi_bool_t result = TRUE;
    scpi_scan_event_t ev;

    while (context->scanner.pos < context->buffer.position) {
        scpiScan_Run(&context->scanner, &context->scan_unit, context->buffer.data, context->buffer.position, FALSE, TRUE, &ev);
        result &= inputEvent(context, &ev);
    }
    return result;
}

/**
 * Scan input that does not fit into the buffer, without storing it,
 * until the end of the message
 * @param context
 * @param data
 * @param len length of data
 * @return number of bytes scanned
 */
static size_t inputDiscard(scpi_t * context, const char * data, size_t len) {
    scpi_scan_event_t ev;
    size_t pos;

    /* positions in the discarded input are not used */
    context->scanner.pos = 0;
    for (;;) {
        scpiScan_Run(&context->scanner, &context->scan_unit, data, len, FALSE, FALSE, &ev);
        pos = context->scanner.pos;
        if (ev.type == SCPI_SCAN_NONE) {
            return pos;
        }
        inputEvent(context, &ev);
        if (context->input_action == SCPI_INPUT_STORE) {
            return pos;
        }
    }
}

/**
 * Interface to the application. Adds data to the input buffer and executes
 * each complete program message unit. With len=0 (END), the rest of the input
 * buffer is executed as the end of the program message.
 *
 * The input buffer must hold the header path and one unit. The rest of a
 * longer unit and of its message is discarded with -363 Input buffer overrun.
 *
 * @param context
 * @param data - data to process
 * @param len - length of data
 * @return FALSE if some data were discarded or there was some error during
 * evaluation of commands
 */
scpi_bool_t SCPI_Input(scpi_t * context, const char * data, int len) {
    scpi_bool_t result = TRUE;
    scpi_scan_event_t ev;
    size_t i = 0;

    if (context == NULL || len < 0) {
        return FALSE;
    }

    if (len == 0) {
        do {
            scpi_bool_t store = context->input_action == SCPI_INPUT_STORE;
            scpiScan_Run(&context->scanner, &context->scan_unit, context->buffer.data,
                    store ? context->buffer.position : context->scanner.pos, TRUE, store, &ev);
            result &= inputEvent(context, &ev);
        } while ((ev.type != SCPI_SCAN_UNIT) || (ev.termination != SCPI_MESSAGE_TERMINATION_END));
    }

    while (i < (size_t) len) {
        size_t n;
        if (context->input_action == SCPI_INPUT_DISCARD) {
            i += inputDiscard(context, data + i, (size_t) len - i);
            result = FALSE;
            continue;
        }
        if (context->buffer.position + 1 >= context->buffer.length) {
            /* Input buffer overrun - discard the rest of the message */
            SCPI_ErrorPush(context, SCPI_ERROR_INPUT_BUFFER_OVERRUN);
            context->input_action = SCPI_INPUT_DISCARD;
            context->buffer.position = 0;
            context->scanner.pos = 0;
            context->input_path = 0;
            continue;
        }
        n = context->buffer.length - 1 - context->buffer.position;
        if (n > (size_t) len - i) {
            n = (size_t) len - i;
        }
        memcpy(context->buffer.data + context->buffer.position, data + i, n);
        context->buffer.position += n;
        i += n;
        result &= inputScan(context);
    }

    context->buffer.data[context->buffer.position] = 0;
    return result;
}

/**
 * Discard all received input not executed yet, e.g. when a client
 * disconnects in the middle of a message. A response to units already
 * executed is ended. Error queue is kept.
 * @param context
 */
void SCPI_InputClear(scpi_t * context) {
    if (context == NULL) {
        return;
    }
    context->buffer.position = 0;
    context->buffer.data[0] = 0;
    context->input_action = SCPI_INPUT_STORE;
    context->input_path = 0;
    scpiScan_Init(&context->scanner, &context->scan_unit, 0);
    messageEnd(context);
}

/* writing results */

/**
 * Write raw string result to the output
 * @param context
 * @param data
 * @return
 */
size_t SCPI_ResultCharacters(scpi_t * context, const char * data, size_t len) {
    size_t result = 0;
    result += writeDelimiter(context);
    result += writeData(context, data, len);
    return result;
}

/**
 * Write short form of choice name, e.g. MIN for MINimum
 * @param context
 * @param options list of choices
 * @param tag tag of the choice
 * @return number of bytes written, 0 if tag is not found or options is NULL
 */
size_t SCPI_ResultChoice(scpi_t * context, const scpi_choice_def_t * options, int32_t tag) {
    const char * name;
    size_t result = 0;
    size_t len;

    if (!SCPI_ChoiceToName(options, tag, &name)) {
        return 0;
    }

    /* SCPI-99 6.2.3: character response data is in short form */
    for (len = 0; name[len] != '\0' && !islower((unsigned char) name[len]); len++) {
    }

    result += writeDelimiter(context);
    if (len > 0) {
        result += writeData(context, name, len);
    } else {
        /* no short form: IEEE 488.2 8.7.1 requires upper case */
        for (; name[len] != '\0'; len++) {
            char c = (char) toupper((unsigned char) name[len]);
            result += writeData(context, &c, 1);
        }
    }
    return result;
}

/**
 * Return prefix of nondecimal base
 * @param base
 * @return
 */
static const char * getBasePrefix(int8_t base) {
    switch (base) {
        case 2: return "#B";
        case 8: return "#Q";
        case 16: return "#H";
        default: return NULL;
    }
}

/**
 * Write signed/unsigned 64 bit integer value in specific base to the result
 * @param context
 * @param val
 * @param base
 * @param sign
 * @return
 */
static size_t resultUInt64BaseSign(scpi_t * context, uint64_t val, int8_t base, scpi_bool_t sign) {
    char buffer[64 + 1];
    const char * basePrefix;
    size_t result = 0;
    size_t len;

    len = UInt64ToStrBaseSign(val, buffer, sizeof (buffer), base, sign);
    basePrefix = getBasePrefix(base);

    result += writeDelimiter(context);
    if (basePrefix != NULL) {
        result += writeData(context, basePrefix, 2);
    }
    result += writeData(context, buffer, len);
    return result;
}

/**
 * Write signed 32 bit integer value to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultInt32(scpi_t * context, int32_t val) {
    return resultUInt64BaseSign(context, (uint64_t) (int64_t) val, 10, TRUE);
}

/**
 * Write unsigned 32 bit integer value in specific base to the result
 * Write signed/unsigned 32 bit integer value in specific base to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultUInt32Base(scpi_t * context, uint32_t val, int8_t base) {
    return resultUInt64BaseSign(context, val, base, FALSE);
}

/**
 * Write signed 64 bit integer value to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultInt64(scpi_t * context, int64_t val) {
    return resultUInt64BaseSign(context, val, 10, TRUE);
}

/**
 * Write unsigned 64 bit integer value in specific base to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultUInt64Base(scpi_t * context, uint64_t val, int8_t base) {
    return resultUInt64BaseSign(context, val, base, FALSE);
}

static size_t resultDoubleN(scpi_t * context, double val, uint8_t digits) {
    char buffer[32];
    size_t len = doubleToStrN(val, buffer, sizeof (buffer), digits);
    return SCPI_ResultCharacters(context, buffer, len);
}

/**
 * Write float (32 bit) value to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultFloat(scpi_t * context, float val) {
    char buffer[32];
    size_t len = SCPI_FloatToStr(val, buffer, sizeof (buffer));
    return SCPI_ResultCharacters(context, buffer, len);
}

/**
 * Write double (64bit) value to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultDouble(scpi_t * context, double val) {
    char buffer[32];
    size_t len = SCPI_DoubleToStr(val, buffer, sizeof (buffer));
    return SCPI_ResultCharacters(context, buffer, len);
}

/**
 * Write float (32bit) value with selected number of significant digits to the result
 * @param context
 * @param val
 * @param digits - 1 to 17, or 0 for the same result as SCPI_ResultFloat;
 *                 custom SCPI_dtostre is limited to 15 digits
 * @return
 */
size_t SCPI_ResultFloatN(scpi_t * context, float val, uint8_t digits) {
    return digits ? resultDoubleN(context, val, digits) : SCPI_ResultFloat(context, val);
}

/**
 * Write double (64bit) value with selected number of significant digits to the result
 * @param context
 * @param val
 * @param digits - 1 to 17, or 0 for the same result as SCPI_ResultDouble;
 *                 custom SCPI_dtostre is limited to 15 digits
 * @return
 */
size_t SCPI_ResultDoubleN(scpi_t * context, double val, uint8_t digits) {
    return digits ? resultDoubleN(context, val, digits) : SCPI_ResultDouble(context, val);
}

/**
 * Write string within "" to the result
 * @param context
 * @param data
 * @return
 */
size_t SCPI_ResultText(scpi_t * context, const char * data) {
    size_t result = 0;
    size_t len = strlen(data);
    const char * quote;
    result += writeDelimiter(context);
    result += writeData(context, "\"", 1);
    while ((quote = strnpbrk(data, len, "\""))) {
        result += writeData(context, data, quote - data + 1);
        result += writeData(context, "\"", 1);
        len -= quote - data + 1;
        data = quote + 1;
    }
    result += writeData(context, data, len);
    result += writeData(context, "\"", 1);
    return result;
}

/**
 * SCPI-99:21.8 Device-dependent error information.
 * Write error information with the following syntax:
 * <Error/event_number>,"<Error/event_description>[;<Device-dependent_info>]"
 * The maximum string length of <Error/event_description> plus <Device-dependent_info>
 * is SCPI_STD_ERROR_DESC_MAX_STRING_LENGTH (255) characters.
 *
 * @param context
 * @param error
 * @return
 */
size_t SCPI_ResultError(scpi_t * context, scpi_error_t * error) {
    size_t result = 0;
    size_t outputlimit = SCPI_STD_ERROR_DESC_MAX_STRING_LENGTH;
    size_t step = 0;
    const char * quote;

    const char * data[SCPIDEFINE_DESCRIPTION_MAX_PARTS];
    size_t len[SCPIDEFINE_DESCRIPTION_MAX_PARTS];
    size_t i;

    data[0] = SCPI_ErrorTranslate(error->error_code);
    len[0] = strlen(data[0]);

#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION
    data[1] = error->device_dependent_info;
#if USE_MEMORY_ALLOCATION_FREE
    len[1] = error->device_dependent_info ? strlen(data[1]) : 0;
#else
    SCPIDEFINE_get_parts(&context->error_info_heap, data[1], &len[1], &data[2], &len[2]);
#endif
#endif

    result += SCPI_ResultInt32(context, error->error_code);
    result += writeDelimiter(context);
    result += writeData(context, "\"", 1);

    for (i = 0; (i < SCPIDEFINE_DESCRIPTION_MAX_PARTS) && data[i] && outputlimit; i++) {
        if (i == 1) {
            result += writeData(context, ";", 1);
            outputlimit -= 1;
        }
        if (len[i] > outputlimit) {
            len[i] = outputlimit;
        }

        while ((quote = strnpbrk(data[i], len[i], "\""))) {
            if ((step = quote - data[i] + 1) >= outputlimit) {
                len[i] -= 1;
                outputlimit -= 1;
                break;
            }
            result += writeData(context, data[i], step);
            result += writeData(context, "\"", 1);
            len[i] -= step;
            outputlimit -= step + 1;
            data[i] = quote + 1;
            if (len[i] > outputlimit) {
                len[i] = outputlimit;
            }
        }

        result += writeData(context, data[i], len[i]);
        outputlimit -= len[i];
    }
    result += writeData(context, "\"", 1);

    return result;
}

/**
 * Write arbitrary block header with length
 * @param context
 * @param len number of data bytes, at most 999999999; exactly len bytes must
 *            then be written by SCPI_ResultArbitraryBlockData before any other result
 * @return
 */
size_t SCPI_ResultArbitraryBlockHeader(scpi_t * context, size_t len) {
    size_t result = 0;
    char block_header[12];
    size_t header_len;

    /* IEEE 488.2 7.7.6.2, 8.7.9: at most 9 length digits */
    if (len > 999999999) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return 0;
    }

    block_header[0] = '#';
    SCPI_UInt32ToStrBase((uint32_t) len, block_header + 2, 10, 10);

    header_len = strlen(block_header + 2);
    block_header[1] = (char) (header_len + '0');

    result  = writeDelimiter(context);
    result += writeData(context, block_header, header_len + 2);
    context->arbitrary_remaining = len;
    return result;
}

/**
 * Add data to arbitrary block
 * @param context
 * @param data
 * @param len
 * @return
 */
size_t SCPI_ResultArbitraryBlockData(scpi_t * context, const void * data, size_t len) {

    if (context->arbitrary_remaining < len) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return 0;
    }

    context->arbitrary_remaining -= len;

    return writeData(context, (const char *) data, len);
}

/**
 * Write arbitrary block program data to the result
 * @param context
 * @param data
 * @param len
 * @return
 */
size_t SCPI_ResultArbitraryBlock(scpi_t * context, const void * data, size_t len) {
    size_t result = 0;
    result += SCPI_ResultArbitraryBlockHeader(context, len);
    result += SCPI_ResultArbitraryBlockData(context, data, len);
    return result;
}

/**
 * Write boolean value to the result
 * @param context
 * @param val
 * @return
 */
size_t SCPI_ResultBool(scpi_t * context, scpi_bool_t val) {
    return resultUInt64BaseSign(context, val ? 1 : 0, 10, FALSE);
}

/* parsing parameters */

/**
 * Invalidate token
 * @param token
 * @param ptr
 */
static void invalidateToken(scpi_token_t * token, char * ptr) {
    token->len = 0;
    token->ptr = ptr;
    token->type = SCPI_TOKEN_UNKNOWN;
}

/**
 * Get one parameter from command line
 * @param context
 * @param parameter
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_Parameter(scpi_t * context, scpi_parameter_t * parameter, scpi_bool_t mandatory) {
    scpi_param_list_t * list;
    scpi_scan_event_t ev;

    if (!parameter) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    invalidateToken(parameter, NULL);

    list = &context->param_list;

    if (context->input_count >= list->elements) {
        if (mandatory) {
            SCPI_ErrorPush(context, SCPI_ERROR_MISSING_PARAMETER);
        } else {
            /* marks missing optional parameter for SCPI_ParamIsValid */
            parameter->type = SCPI_TOKEN_PROGRAM_MNEMONIC;
        }
        return FALSE;
    }
    context->input_count++;

    do {
        scpiScan_Run(&list->scanner, NULL, list->data, list->end, TRUE, FALSE, &ev);
    } while ((ev.type != SCPI_SCAN_ELEMENT) && (ev.type != SCPI_SCAN_UNIT));
    if (ev.type != SCPI_SCAN_ELEMENT) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }
    parameter->type = (scpi_token_type_t) list->scanner.element_type;
    parameter->ptr = list->data + list->scanner.element_start;
    parameter->len = (int) (list->scanner.element_end - list->scanner.element_start);

    switch (parameter->type) {
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
        case SCPI_TOKEN_PROGRAM_MNEMONIC:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
        case SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA:
        case SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA:
        case SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA:
        case SCPI_TOKEN_PROGRAM_EXPRESSION:
            return TRUE;
        default:
            invalidateToken(parameter, NULL);
            SCPI_ErrorPush(context, SCPI_ERROR_INVALID_STRING_DATA);
            return FALSE;
    }
}

/**
 * Detect if parameter is number
 * @param parameter
 * @param suffixAllowed
 * @return
 */
scpi_bool_t SCPI_ParamIsNumber(scpi_parameter_t * parameter, scpi_bool_t suffixAllowed) {
    switch (parameter->type) {
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
            return TRUE;
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
            return suffixAllowed;
        default:
            return FALSE;
    }
}

/* IEEE 488.2 7.7.2.4.1 */
scpi_bool_t paramToDecimal(scpi_t * context, const scpi_parameter_t * parameter, scpi_decimal_t * decimal) {
    if (strToDecimal(parameter->ptr, parameter->len, decimal) == 0) {
        return FALSE;
    }
    if (decimal->mantissa_len > 255) {
        SCPI_ErrorPush(context, SCPI_ERROR_TOO_MANY_DIGITS);
        return FALSE;
    }
    if (decimal->exponent_value > 32000) {
        SCPI_ErrorPush(context, SCPI_ERROR_EXPONENT_TOO_LONG);
        return FALSE;
    }
    return TRUE;
}

static scpi_bool_t ParamNondecimalToUInt64(scpi_t * context, scpi_parameter_t * parameter, uint64_t * value, uint64_t max) {
    uint64_t result = 0;
    unsigned int base = parameter->type == SCPI_TOKEN_HEXNUM ? 16 : parameter->type == SCPI_TOKEN_OCTNUM ? 8 : 2;
    unsigned int digit;
    int i;

    for (i = 0; i < parameter->len; i++) {
        digit = isdigit((unsigned char) parameter->ptr[i]) ? parameter->ptr[i] - '0' : tolower((unsigned char) parameter->ptr[i]) - 'a' + 10;
        if (result > (max - digit) / base) {
            SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
            return FALSE;
        }
        result = result * base + digit;
    }
    *value = result;
    return TRUE;
}

static scpi_bool_t ParamDecimalToUInt64(scpi_t * context, scpi_parameter_t * parameter, uint64_t * value, uint64_t max_positive, uint64_t max_negative) {
    scpi_decimal_t decimal;
    uint64_t magnitude;

    if (!paramToDecimal(context, parameter, &decimal)) {
        return FALSE;
    }
    if (!decimalToUInt64(&decimal, &magnitude) || magnitude > (decimal.negative ? max_negative : max_positive)) {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
        return FALSE;
    }
    *value = decimal.negative ? 0 - magnitude : magnitude;
    return TRUE;
}

/**
 * Convert parameter to integer
 * @param context
 * @param parameter
 * @param value result, two's complement if negative
 * @param max maximum of the unsigned type
 * @param sign
 * @return TRUE if succesful
 */
static scpi_bool_t ParamToInteger(scpi_t * context, scpi_parameter_t * parameter, uint64_t * value, uint64_t max, scpi_bool_t sign) {
    switch (parameter->type) {
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
            return ParamNondecimalToUInt64(context, parameter, value, max);
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
            return ParamDecimalToUInt64(context, parameter, value, sign ? max >> 1 : max, sign ? (max >> 1) + 1 : 0);
        default:
            return FALSE;
    }
}

/**
 * Convert parameter to signed/unsigned 32 bit integer
 * @param context
 * @param parameter
 * @param value result
 * @param sign
 * @return TRUE if succesful
 */
static scpi_bool_t ParamSignToUInt32(scpi_t * context, scpi_parameter_t * parameter, uint32_t * value, scpi_bool_t sign) {
    uint64_t value64;

    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }
    if (!ParamToInteger(context, parameter, &value64, 0xFFFFFFFFUL, sign)) {
        return FALSE;
    }
    *value = (uint32_t) value64;
    return TRUE;
}

/**
 * Convert parameter to signed/unsigned 64 bit integer
 * @param context
 * @param parameter
 * @param value result
 * @param sign
 * @return TRUE if succesful
 */
static scpi_bool_t ParamSignToUInt64(scpi_t * context, scpi_parameter_t * parameter, uint64_t * value, scpi_bool_t sign) {
    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }
    return ParamToInteger(context, parameter, value, (uint64_t) -1, sign);
}

/**
 * Convert parameter to signed 32 bit integer
 * @param context
 * @param parameter
 * @param value result
 * @return TRUE if succesful
 */
scpi_bool_t SCPI_ParamToInt32(scpi_t * context, scpi_parameter_t * parameter, int32_t * value) {
    return ParamSignToUInt32(context, parameter, (uint32_t *) value, TRUE);
}

/**
 * Convert parameter to unsigned 32 bit integer
 * @param context
 * @param parameter
 * @param value result
 * @return TRUE if succesful
 */
scpi_bool_t SCPI_ParamToUInt32(scpi_t * context, scpi_parameter_t * parameter, uint32_t * value) {
    return ParamSignToUInt32(context, parameter, value, FALSE);
}

/**
 * Convert parameter to signed 64 bit integer
 * @param context
 * @param parameter
 * @param value result
 * @return TRUE if succesful
 */
scpi_bool_t SCPI_ParamToInt64(scpi_t * context, scpi_parameter_t * parameter, int64_t * value) {
    return ParamSignToUInt64(context, parameter, (uint64_t *) value, TRUE);
}

/**
 * Convert parameter to unsigned 32 bit integer
 * @param context
 * @param parameter
 * @param value result
 * @return TRUE if succesful
 */
scpi_bool_t SCPI_ParamToUInt64(scpi_t * context, scpi_parameter_t * parameter, uint64_t * value) {
    return ParamSignToUInt64(context, parameter, value, FALSE);
}

/**
 * Convert INFinity, NINFinity and NAN to double
 * @param parameter
 * @param value result
 * @return TRUE if succesful, always FALSE if USE_IEEE754_NUMBERS is 0
 */
static scpi_bool_t specialToDouble(const scpi_parameter_t * parameter, double * value) {
#if USE_IEEE754_NUMBERS
    if (parameter->type != SCPI_TOKEN_PROGRAM_MNEMONIC) {
        return FALSE;
    }
    if (matchPattern("INFinity", parameter->ptr, parameter->len, NULL) == MATCH_OK) {
        *value = INFINITY;
    } else if (matchPattern("NINFinity", parameter->ptr, parameter->len, NULL) == MATCH_OK) {
        *value = -INFINITY;
    } else if (matchPattern("NAN", parameter->ptr, parameter->len, NULL) == MATCH_OK) {
        *value = NAN;
    } else {
        return FALSE;
    }
    return TRUE;
#else
    (void) parameter;
    (void) value;
    return FALSE;
#endif
}

/**
 * Convert parameter to float (32 bit)
 * @param context
 * @param parameter
 * @param value result
 * @return TRUE if succesful
 */
scpi_bool_t SCPI_ParamToFloat(scpi_t * context, scpi_parameter_t * parameter, float * value) {
    scpi_bool_t result;
    uint32_t valint;
    float val;
    double special;
    scpi_decimal_t decimal;

    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    switch (parameter->type) {
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
            result = SCPI_ParamToUInt32(context, parameter, &valint);
            if (result) {
                *value = valint;
            }
            break;
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
            result = paramToDecimal(context, parameter, &decimal);
            if (result) {
                val = doubleToFloat(decimalToDouble(&decimal));
            }
            /* SCPI-99 7.2 */
            if (result && (val > MAX_FLOAT_VALUE || val < -MAX_FLOAT_VALUE)) {
                SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
                result = FALSE;
            }
            if (result) {
                *value = val;
            }
            break;
        default:
            result = specialToDouble(parameter, &special);
            if (result) {
                *value = (float) special;
            }
    }
    return result;
}

/**
 * Convert parameter to double (64 bit)
 * @param context
 * @param parameter
 * @param value result
 * @return TRUE if succesful
 */
scpi_bool_t SCPI_ParamToDouble(scpi_t * context, scpi_parameter_t * parameter, double * value) {
    scpi_bool_t result;
    uint64_t valint;
    double val;
    scpi_decimal_t decimal;

    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    switch (parameter->type) {
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
            result = SCPI_ParamToUInt64(context, parameter, &valint);
            if (result) {
                *value = valint;
            }
            break;
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
            result = paramToDecimal(context, parameter, &decimal);
            if (result) {
                val = decimalToDouble(&decimal);
            }
            /* SCPI-99 7.2 */
            if (result && (val > MAX_DOUBLE_VALUE || val < -MAX_DOUBLE_VALUE)) {
                SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
                result = FALSE;
            }
            if (result) {
                *value = val;
            }
            break;
        default:
            result = specialToDouble(parameter, value);
    }
    return result;
}

/**
 * Read numeric parameter without suffix
 * @param context
 * @param value - checked not to be NULL before the parameter is read
 * @param param
 * @param mandatory
 * @param floating - accept also numbers of specialToDouble
 * @return
 */
static scpi_bool_t ParamNumeric(scpi_t * context, const void * value, scpi_parameter_t * param, scpi_bool_t mandatory, scpi_bool_t floating) {
    double special;

    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }
    if (!SCPI_Parameter(context, param, mandatory)) {
        return FALSE;
    }
    if (!SCPI_ParamIsNumber(param, FALSE) && !(floating && specialToDouble(param, &special))) {
        SCPI_ErrorPush(context, SCPI_ParamIsNumber(param, TRUE) ? SCPI_ERROR_SUFFIX_NOT_ALLOWED : SCPI_ERROR_DATA_TYPE_ERROR);
        return FALSE;
    }
    return TRUE;
}

/**
 * Read floating point float (32 bit) parameter
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamFloat(scpi_t * context, float * value, scpi_bool_t mandatory) {
    scpi_parameter_t param;

    return ParamNumeric(context, value, &param, mandatory, TRUE)
            && SCPI_ParamToFloat(context, &param, value);
}

/**
 * Read floating point double (64 bit) parameter
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamDouble(scpi_t * context, double * value, scpi_bool_t mandatory) {
    scpi_parameter_t param;

    return ParamNumeric(context, value, &param, mandatory, TRUE)
            && SCPI_ParamToDouble(context, &param, value);
}

/**
 * Read signed/unsigned 32 bit integer parameter
 * @param context
 * @param value
 * @param mandatory
 * @param sign
 * @return
 */
static scpi_bool_t ParamSignUInt32(scpi_t * context, uint32_t * value, scpi_bool_t mandatory, scpi_bool_t sign) {
    scpi_parameter_t param;

    return ParamNumeric(context, value, &param, mandatory, FALSE)
            && ParamSignToUInt32(context, &param, value, sign);
}

/**
 * Read signed/unsigned 64 bit integer parameter
 * @param context
 * @param value
 * @param mandatory
 * @param sign
 * @return
 */
static scpi_bool_t ParamSignUInt64(scpi_t * context, uint64_t * value, scpi_bool_t mandatory, scpi_bool_t sign) {
    scpi_parameter_t param;

    return ParamNumeric(context, value, &param, mandatory, FALSE)
            && ParamSignToUInt64(context, &param, value, sign);
}

/**
 * Read signed 32 bit integer parameter
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamInt32(scpi_t * context, int32_t * value, scpi_bool_t mandatory) {
    return ParamSignUInt32(context, (uint32_t *) value, mandatory, TRUE);
}

/**
 * Read unsigned 32 bit integer parameter
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamUInt32(scpi_t * context, uint32_t * value, scpi_bool_t mandatory) {
    return ParamSignUInt32(context, value, mandatory, FALSE);
}

/**
 * Read signed 64 bit integer parameter
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamInt64(scpi_t * context, int64_t * value, scpi_bool_t mandatory) {
    return ParamSignUInt64(context, (uint64_t *) value, mandatory, TRUE);
}

/**
 * Read unsigned 64 bit integer parameter
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamUInt64(scpi_t * context, uint64_t * value, scpi_bool_t mandatory) {
    return ParamSignUInt64(context, value, mandatory, FALSE);
}

/**
 * Read character parameter
 * @param context
 * @param value - pointer into the input buffer, valid only in the command callback
 * @param len
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamCharacters(scpi_t * context, const char ** value, size_t * len, scpi_bool_t mandatory) {
    scpi_bool_t result;
    scpi_parameter_t param;

    if (!value || !len) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    result = SCPI_Parameter(context, &param, mandatory);
    if (result) {
        switch (param.type) {
            case SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA:
            case SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA:
                *value = param.ptr + 1;
                *len = param.len - 2;
                break;
            default:
                *value = param.ptr;
                *len = param.len;
                break;
        }

        /* TODO: return also parameter type (ProgramMnemonic, ArbitraryBlockProgramData, SingleQuoteProgramData, DoubleQuoteProgramData */
    }

    return result;
}

/**
 * Get arbitrary block program data and returns pointer to data
 * @param context
 * @param value result pointer to data, valid only in the command callback
 * @param len result length of data
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamArbitraryBlock(scpi_t * context, const char ** value, size_t * len, scpi_bool_t mandatory) {
    scpi_bool_t result;
    scpi_parameter_t param;

    if (!value || !len) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    result = SCPI_Parameter(context, &param, mandatory);
    if (result) {
        if (param.type == SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA) {
            *value = param.ptr;
            *len = param.len;
        } else {
            SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
            result = FALSE;
        }
    }

    return result;
}

/**
 * Copy string parameter to buffer, NUL is appended only if there is room
 * @param context
 * @param buffer
 * @param buffer_len
 * @param copy_len - number of characters copied
 * @param mandatory
 * @return TRUE on success, FALSE on error, e.g. -223 if the text does not fit
 */
scpi_bool_t SCPI_ParamCopyText(scpi_t * context, char * buffer, size_t buffer_len, size_t * copy_len, scpi_bool_t mandatory) {
    scpi_bool_t result;
    scpi_parameter_t param;
    size_t i_from;
    size_t i_to;
    char quote;

    if (!buffer || !copy_len) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    result = SCPI_Parameter(context, &param, mandatory);
    if (result) {

        switch (param.type) {
            case SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA:
            case SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA:
                quote = param.type == SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA ? '\'' : '"';
                for (i_from = 1, i_to = 0; i_from < (size_t) (param.len - 1); i_from++) {
                    if (i_to >= buffer_len) {
                        SCPI_ErrorPush(context, SCPI_ERROR_TOO_MUCH_DATA);
                        result = FALSE;
                        break;
                    }
                    buffer[i_to] = param.ptr[i_from];
                    i_to++;
                    if (param.ptr[i_from] == quote) {
                        i_from++;
                    }
                }
                *copy_len = i_to;
                if (i_to < buffer_len) {
                    buffer[i_to] = 0;
                }
                break;
            default:
                SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
                result = FALSE;
        }
    }

    return result;
}

/**
 * Convert parameter to choice
 * @param context
 * @param parameter - should be PROGRAM_MNEMONIC
 * @param options - NULL terminated list of choices
 * @param value - index to options
 * @return
 */
scpi_bool_t SCPI_ParamToChoice(scpi_t * context, scpi_parameter_t * parameter, const scpi_choice_def_t * options, int32_t * value) {
    size_t res;
    scpi_bool_t result = FALSE;

    if (!options || !value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    if (parameter->type == SCPI_TOKEN_PROGRAM_MNEMONIC) {
        for (res = 0; options[res].name; ++res) {
            if (matchPattern(options[res].name, parameter->ptr, parameter->len, NULL) == MATCH_OK) {
                *value = options[res].tag;
                result = TRUE;
                break;
            }
        }

        if (!result) {
            SCPI_ErrorPush(context, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
        }
    } else {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
    }

    return result;
}

/**
 * Find tag in choices and returns its first textual representation
 * @param options specifications of choices numbers (patterns)
 * @param tag numerical representatio of choice
 * @param text result text
 * @return TRUE if succesfule, else FALSE
 */
scpi_bool_t SCPI_ChoiceToName(const scpi_choice_def_t * options, int32_t tag, const char ** text) {
    int i;

    if (!options) {
        return FALSE;
    }

    for (i = 0; options[i].name != NULL; i++) {
        if (options[i].tag == tag) {
            *text = options[i].name;
            return TRUE;
        }
    }

    return FALSE;
}

/*
 * Definition of BOOL choice list
 */
const scpi_choice_def_t scpi_bool_def[] = {
    {"OFF", 0},
    {"ON", 1},
    SCPI_CHOICE_LIST_END /* termination of option list */
};

/**
 * Read BOOL parameter (0,1,ON,OFF)
 * @param context
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamBool(scpi_t * context, scpi_bool_t * value, scpi_bool_t mandatory) {
    scpi_bool_t result;
    scpi_parameter_t param;
    int32_t intval;
    uint64_t magnitude;
    scpi_decimal_t decimal;

    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    result = SCPI_Parameter(context, &param, mandatory);

    if (result) {
        if (param.type == SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA) {
            if (!paramToDecimal(context, &param, &decimal)) {
                return FALSE;
            }
            *value = (!decimalToUInt64(&decimal, &magnitude) || magnitude != 0) ? TRUE : FALSE;
        } else {
            result = SCPI_ParamToChoice(context, &param, scpi_bool_def, &intval);
            if (result) {
                *value = intval ? TRUE : FALSE;
            }
        }
    }

    return result;
}

/**
 * Read value from list of options
 * @param context
 * @param options
 * @param value
 * @param mandatory
 * @return
 */
scpi_bool_t SCPI_ParamChoice(scpi_t * context, const scpi_choice_def_t * options, int32_t * value, scpi_bool_t mandatory) {
    scpi_bool_t result;
    scpi_parameter_t param;

    if (!options || !value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    result = SCPI_Parameter(context, &param, mandatory);
    if (result) {
        result = SCPI_ParamToChoice(context, &param, options, value);
    }

    return result;
}

static match_result_t matchCurrent(scpi_t * context, const char * cmd, size_t len, int32_t * numbers, size_t numbers_len, int32_t default_value) {
    const scpi_command_t * current = context->param_list.cmd;

    if (!current) {
        return MATCH_NONE;
    }

#if USE_COMMAND_SUBTABLES
    return findCommand(context->cmdlist, &current, cmd, len, numbers, numbers_len, default_value);
#else
    return matchCommand(current->pattern, cmd, len, numbers, numbers_len, default_value);
#endif
}

/**
 * Check current command
 *  - suitable for one handle to multiple commands
 * @param context
 * @param cmd
 * @return
 */
scpi_bool_t SCPI_IsCmd(scpi_t * context, const char * cmd) {
    return matchCurrent(context, cmd, strlen(cmd), NULL, 0, 0) == MATCH_OK;
}

#if USE_COMMAND_TAGS

/**
 * Return the .tag field of the matching scpi_command_t
 * @param context
 * @return
 */
int32_t SCPI_CmdTag(scpi_t * context) {
    if (context->param_list.cmd) {
        return context->param_list.cmd->tag;
    } else {
        return 0;
    }
}
#endif /* USE_COMMAND_TAGS */

scpi_bool_t SCPI_Match(const char * pattern, const char * value, size_t len) {
    return matchCommand(pattern, value, SCPIDEFINE_strnlen(value, len), NULL, 0, 0) == MATCH_OK;
}

scpi_bool_t SCPI_CommandNumbers(scpi_t * context, int32_t * numbers, size_t len, int32_t default_value) {
    return matchCurrent(context, context->param_list.cmd_raw.data, context->param_list.cmd_raw.length, numbers, len, default_value) == MATCH_OK;
}

/**
 * If SCPI_Parameter() returns FALSE, this function can detect, if the parameter
 * is just missing (TRUE) or if there was an error during processing of the command (FALSE)
 * @param parameter
 * @return
 */
scpi_bool_t SCPI_ParamIsValid(scpi_parameter_t * parameter) {
    return parameter->type == SCPI_TOKEN_UNKNOWN ? FALSE : TRUE;
}

/**
 * Returns TRUE if there was an error during parameter handling
 * @param context
 * @return
 */
scpi_bool_t SCPI_ParamErrorOccurred(scpi_t * context) {
    return context->cmd_error;
}

/**
 * Result binary array and swap bytes if needed (native endiannes != required endiannes)
 * @param context
 * @param array
 * @param count
 * @param item_size
 * @param format
 * @return
 */
size_t produceResultArrayBinary(scpi_t * context, const void * array, size_t count, size_t item_size, scpi_array_format_t format) {

    if (SCPI_GetNativeFormat() == format) {
        switch (item_size) {
            case 1:
            case 2:
            case 4:
            case 8:
                return SCPI_ResultArbitraryBlock(context, array, count * item_size);
            default:
                SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
                return 0;
        }
    } else {
        size_t result = 0;
        size_t i;
        switch (item_size) {
            case 1:
            case 2:
            case 4:
            case 8:
                result += SCPI_ResultArbitraryBlockHeader(context, count * item_size);
                break;
            default:
                SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
                return 0;
        }

        switch (item_size) {
            case 1:
                result += SCPI_ResultArbitraryBlockData(context, array, count);
                break;
            case 2:
                for (i = 0; i < count; i++) {
                    uint16_t val = SCPI_Swap16(((uint16_t*) array)[i]);
                    result += SCPI_ResultArbitraryBlockData(context, &val, item_size);
                }
                break;
            case 4:
                for (i = 0; i < count; i++) {
                    uint32_t val = SCPI_Swap32(((uint32_t*) array)[i]);
                    result += SCPI_ResultArbitraryBlockData(context, &val, item_size);
                }
                break;
            case 8:
                for (i = 0; i < count; i++) {
                    uint64_t val = SCPI_Swap64(((uint64_t*) array)[i]);
                    result += SCPI_ResultArbitraryBlockData(context, &val, item_size);
                }
                break;
        }

        return result;
    }
}


#define RESULT_ARRAY(func, type) do {\
    size_t result = 0;\
    if (format == SCPI_FORMAT_SELECTED) {\
        result = resultArraySelected(context, array, count, type, sizeof(*array));\
    } else if (format == SCPI_FORMAT_ASCII) {\
        size_t i;\
        for (i = 0; i < count; i++) {\
            result += func(context, array[i]);\
        }\
    } else {\
        result = produceResultArrayBinary(context, array, count, sizeof(*array), format);\
    }\
    return result;\
} while(0)

/**
 * Result array of signed 8bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayInt8(scpi_t * context, const int8_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultInt8, SCPI_DATA_INTEGER);
}

/**
 * Result array of unsigned 8bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayUInt8(scpi_t * context, const uint8_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultUInt8, SCPI_DATA_UINTEGER);
}

/**
 * Result array of signed 16bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayInt16(scpi_t * context, const int16_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultInt16, SCPI_DATA_INTEGER);
}

/**
 * Result array of unsigned 16bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayUInt16(scpi_t * context, const uint16_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultUInt16, SCPI_DATA_UINTEGER);
}

/**
 * Result array of signed 32bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayInt32(scpi_t * context, const int32_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultInt32, SCPI_DATA_INTEGER);
}

/**
 * Result array of unsigned 32bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayUInt32(scpi_t * context, const uint32_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultUInt32, SCPI_DATA_UINTEGER);
}

/**
 * Result array of signed 64bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayInt64(scpi_t * context, const int64_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultInt64, SCPI_DATA_INTEGER);
}

/**
 * Result array of unsigned 64bit integers
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayUInt64(scpi_t * context, const uint64_t * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultUInt64, SCPI_DATA_UINTEGER);
}

/**
 * Result array of floats
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayFloat(scpi_t * context, const float * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultFloat, SCPI_DATA_REAL);
}

/**
 * Result array of doubles
 * @param context
 * @param array
 * @param count
 * @param format
 * @return
 */
size_t SCPI_ResultArrayDouble(scpi_t * context, const double * array, size_t count, scpi_array_format_t format) {
    RESULT_ARRAY(SCPI_ResultDouble, SCPI_DATA_REAL);
}

/**
 * Detect if the next parameter is arbitrary block, the parameter is not consumed
 * @param context
 * @return
 */
static scpi_bool_t nextIsArbitraryBlock(scpi_t * context) {
    const scpi_scanner_t scanner = context->param_list.scanner;
    const int_fast16_t input_count = context->input_count;
    scpi_parameter_t param;
    scpi_bool_t result;

    result = SCPI_Parameter(context, &param, FALSE) && (param.type == SCPI_TOKEN_ARBITRARY_BLOCK_PROGRAM_DATA);
    context->param_list.scanner = scanner;
    context->input_count = input_count;
    return result;
}

/**
 * Read array from arbitrary block and swap bytes if needed (native endiannes != required endiannes)
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param type - SCPI_DATA_INTEGER, SCPI_DATA_UINTEGER or SCPI_DATA_REAL
 * @param item_size - 1, 2, 4 or 8
 * @param o_count - real number of filled elements
 * @param format
 * @return TRUE on success
 */
static scpi_bool_t paramArrayBinary(scpi_t * context, void * data, size_t i_count, scpi_data_type_t type, size_t item_size, size_t * o_count, scpi_array_format_t format) {
    scpi_data_type_t block_type = type;
    size_t block_size = item_size;
    size_t swap;
    char native[8];
    const char * block;
    size_t len;
    size_t i;
    size_t k;

    *o_count = 0;
    if (format == SCPI_FORMAT_SELECTED) {
        block_type = context->data_format.type;
        block_size = context->data_format.length / 8;
        format = context->data_format.border;
    }
    if (!isBlockType(block_type)) {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
        return FALSE;
    }
    if (!SCPI_ParamArbitraryBlock(context, &block, &len, TRUE)) {
        return FALSE;
    }
    if (len % block_size != 0) {
        SCPI_ErrorPush(context, SCPI_ERROR_INVALID_BLOCK_DATA);
        return FALSE;
    }
    if (len / block_size > i_count) {
        SCPI_ErrorPush(context, SCPI_ERROR_TOO_MUCH_DATA);
        return FALSE;
    }
    swap = (SCPI_GetNativeFormat() == format) ? 0 : block_size - 1;
    for (i = 0; i < len / block_size; i++) {
        for (k = 0; k < block_size; k++) {
            native[k] = block[i * block_size + (k ^ swap)];
        }
        if (!convertNumber(native, block_type, block_size, (char *) data + i * item_size, type, item_size)) {
            SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
            return FALSE;
        }
    }
    *o_count = len / block_size;
    return TRUE;
}

/*
 * Template macro to generate all SCPI_ParamArrayXYZ function
 * SCPI-99 Vol. 2 9.2: ASCII data are always valid
 */
#define PARAM_ARRAY_TEMPLATE(func, type) do{\
    if ((format != SCPI_FORMAT_ASCII) && nextIsArbitraryBlock(context)) {\
        return paramArrayBinary(context, data, i_count, type, sizeof (*data), o_count, format);\
    }\
    for (*o_count = 0; *o_count < i_count; (*o_count)++) {\
        if (!mandatory && (context->input_count >= context->param_list.elements)) {\
            break;\
        }\
        if (!func(context, &data[*o_count], mandatory)) {\
            return FALSE;\
        }\
        mandatory = FALSE;\
    }\
    return mandatory ? FALSE : TRUE;\
}while(0)

/**
 * Read list of values up to i_count, or one arbitrary block if format is binary
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param o_count - real number of filled elements
 * @param format - format of arbitrary block, a list of values is accepted in any format
 * @param mandatory
 * @return TRUE on success
 */
scpi_bool_t SCPI_ParamArrayInt32(scpi_t * context, int32_t *data, size_t i_count, size_t *o_count, scpi_array_format_t format, scpi_bool_t mandatory) {
    PARAM_ARRAY_TEMPLATE(SCPI_ParamInt32, SCPI_DATA_INTEGER);
}

/**
 * Read list of values up to i_count, or one arbitrary block if format is binary
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param o_count - real number of filled elements
 * @param format - format of arbitrary block, a list of values is accepted in any format
 * @param mandatory
 * @return TRUE on success
 */
scpi_bool_t SCPI_ParamArrayUInt32(scpi_t * context, uint32_t *data, size_t i_count, size_t *o_count, scpi_array_format_t format, scpi_bool_t mandatory) {
    PARAM_ARRAY_TEMPLATE(SCPI_ParamUInt32, SCPI_DATA_UINTEGER);
}

/**
 * Read list of values up to i_count, or one arbitrary block if format is binary
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param o_count - real number of filled elements
 * @param format - format of arbitrary block, a list of values is accepted in any format
 * @param mandatory
 * @return TRUE on success
 */
scpi_bool_t SCPI_ParamArrayInt64(scpi_t * context, int64_t *data, size_t i_count, size_t *o_count, scpi_array_format_t format, scpi_bool_t mandatory) {
    PARAM_ARRAY_TEMPLATE(SCPI_ParamInt64, SCPI_DATA_INTEGER);
}

/**
 * Read list of values up to i_count, or one arbitrary block if format is binary
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param o_count - real number of filled elements
 * @param format - format of arbitrary block, a list of values is accepted in any format
 * @param mandatory
 * @return TRUE on success
 */
scpi_bool_t SCPI_ParamArrayUInt64(scpi_t * context, uint64_t *data, size_t i_count, size_t *o_count, scpi_array_format_t format, scpi_bool_t mandatory) {
    PARAM_ARRAY_TEMPLATE(SCPI_ParamUInt64, SCPI_DATA_UINTEGER);
}

/**
 * Read list of values up to i_count, or one arbitrary block if format is binary
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param o_count - real number of filled elements
 * @param format - format of arbitrary block, a list of values is accepted in any format
 * @param mandatory
 * @return TRUE on success
 */
scpi_bool_t SCPI_ParamArrayFloat(scpi_t * context, float *data, size_t i_count, size_t *o_count, scpi_array_format_t format, scpi_bool_t mandatory) {
    PARAM_ARRAY_TEMPLATE(SCPI_ParamFloat, SCPI_DATA_REAL);
}

/**
 * Read list of values up to i_count, or one arbitrary block if format is binary
 * @param context
 * @param data - array to fill
 * @param i_count - number of elements of data
 * @param o_count - real number of filled elements
 * @param format - format of arbitrary block, a list of values is accepted in any format
 * @param mandatory
 * @return TRUE on success
 */
scpi_bool_t SCPI_ParamArrayDouble(scpi_t * context, double *data, size_t i_count, size_t *o_count, scpi_array_format_t format, scpi_bool_t mandatory) {
    PARAM_ARRAY_TEMPLATE(SCPI_ParamDouble, SCPI_DATA_REAL);
}
