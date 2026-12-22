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
 * @file   help.c
 *
 * @brief  SCPI-99 Vol.2 21.9 SYSTem:HELP subsystem
 *
 *
 */

#include <string.h>

#include "scpi/parser.h"
#include "scpi/help.h"
#include "scpi/error.h"
#include "scpi/utils.h"
#include "utils_private.h"

/**
 * Called for each command
 * @param path - the command as a table with one entry, the prefixes of
 *               subtables are linked by .commands from the root
 * @param command - entry of the original table
 * @param arg
 * @return TRUE to stop
 */
typedef scpi_bool_t (*visit_command_t)(const scpi_command_t * path, const scpi_command_t * command, void * arg);

struct _headers_t {
    scpi_t * context;
    /* NULL to count the length only */
    scpi_t * output;
    size_t len;
};
typedef struct _headers_t headers_t;

static scpi_bool_t visitTable(const scpi_command_t * table, const scpi_command_t * root, scpi_command_t * entry, visit_command_t visit, void * arg) {
    scpi_bool_t stop = FALSE;

    for (; !stop && (table->pattern != NULL); table++) {
        *entry = *table;
#if USE_COMMAND_SUBTABLES
        if (table->commands) {
            scpi_command_t next[2] = {SCPI_CMD_LIST_END, SCPI_CMD_LIST_END};

            entry->commands = next;
            stop = visitTable(table->commands, root, next, visit, arg);
            entry->commands = NULL;
            continue;
        }
#endif
        stop = visit(root, table, arg);
    }
    return stop;
}

/**
 * Visit all commands of a table and of its subtables
 * @param table
 * @param visit
 * @param arg
 * @return TRUE if stopped by visit
 */
static scpi_bool_t visitCommands(const scpi_command_t * table, visit_command_t visit, void * arg) {
    scpi_command_t root[2] = {SCPI_CMD_LIST_END, SCPI_CMD_LIST_END};

    return visitTable(table, root, root, visit, arg);
}

static char nextChar(const scpi_command_t ** path, const char ** pattern) {
    while ((**pattern == '\0') && SUBTABLE(*path)) {
        *path = SUBTABLE(*path);
        *pattern = (*path)->pattern;
    }
    return (**pattern == '\0') ? '\0' : *(*pattern)++;
}

/* visit_command_t, stop at the other form of the command/query pair */
static scpi_bool_t isPair(const scpi_command_t * path, const scpi_command_t * command, void * arg) {
    const scpi_command_t * other = (const scpi_command_t *) arg;
    const char * pattern = path->pattern;
    const char * other_pattern = other->pattern;
    char c;
    char o;
    scpi_bool_t start = TRUE;

    (void) command;
    do {
        c = nextChar(&path, &pattern);
        o = nextChar(&other, &other_pattern);
        if (start) {
            /* the first ':' can be omitted in patterns */
            if ((c == ':') && (o != ':')) {
                c = nextChar(&path, &pattern);
            } else if ((o == ':') && (c != ':')) {
                o = nextChar(&other, &other_pattern);
            }
            start = (c == '[');
        }
    } while ((c == o) && (c != '\0'));
    return ((c == '?') && (o == '\0')) || ((c == '\0') && (o == '?'));
}

static void writeHeaders(headers_t * headers, const char * data, size_t len) {
    if (headers->output) {
        SCPI_ResultArbitraryBlockData(headers->output, data, len);
    }
    headers->len += len;
}

/* visit_command_t, write one <SCPI header> or <common header> */
static scpi_bool_t writeHeader(const scpi_command_t * path, const scpi_command_t * command, void * arg) {
    headers_t * headers = (headers_t *) arg;
    size_t len = strlen(command->pattern);
    scpi_bool_t query = (len > 0) && (command->pattern[len - 1] == '?');
    /* SCPI-99 Vol.2 21.9.1: *OPC and *OPC? are no pair */
    scpi_bool_t pair = (strncmp(path->pattern, "*OPC", 4) != 0)
            && visitCommands(headers->context->cmdlist, isPair, (void *) path);
    scpi_bool_t start = TRUE;
    const char * pattern;

    if (query && pair) {
        return FALSE;
    }

    for (; path; path = SUBTABLE(path)) {
        pattern = path->pattern;
        while (*pattern != '\0') {
            if (start && (*pattern != '[')) {
                start = FALSE;
                if ((*pattern != ':') && (*pattern != '*')) {
                    writeHeaders(headers, ":", 1);
                }
            }
            if (*pattern == '#') {
                /* allowed suffixes are known only to the command callback */
                writeHeaders(headers, "{?:?}", 5);
                pattern++;
            } else {
                len = start ? 1 : strcspn(pattern, "#");
                writeHeaders(headers, pattern, len);
                pattern += len;
            }
        }
    }
    if (query) {
        writeHeaders(headers, "/qonly/", 7);
    } else if (!pair) {
        writeHeaders(headers, "/nquery/", 8);
    }
    writeHeaders(headers, "\n", 1);
    return FALSE;
}

/**
 * SYSTem:HELP:HEADers?
 * SCPI-99 Vol.2 21.9.1
 * @param context
 * @return
 */
scpi_result_t SCPI_SystemHelpHeadersQ(scpi_t * context) {
    headers_t headers;
    size_t len;

    headers.context = context;
    headers.output = NULL;
    headers.len = 1;
    visitCommands(context->cmdlist, writeHeader, &headers);
    len = headers.len;

    SCPI_ResultArbitraryBlockHeader(context, len);
    headers.output = context;
    writeHeaders(&headers, "\n", 1);
    visitCommands(context->cmdlist, writeHeader, &headers);
    return SCPI_RES_OK;
}

#if USE_COMMAND_SYNTAX

/* suffixes of further nodes are always shown as omitted */
#define SYNTAX_NUMBERS 16

struct _syntax_t {
    scpi_t * context;
    const scpi_command_t * command;
    const char * header;
    size_t len;
};
typedef struct _syntax_t syntax_t;

static void writeSyntax(scpi_t * context, const char * data, size_t len) {
    if (len > 0) {
        context->interface->write(context, data, len);
    }
}

/* visit_command_t, write syntax of the command and stop if it is the wanted one */
static scpi_bool_t writeCommandSyntax(const scpi_command_t * path, const scpi_command_t * command, void * arg) {
    const syntax_t * syntax = (const syntax_t *) arg;
    const scpi_command_t * found = NULL;
    int32_t numbers[SYNTAX_NUMBERS];
    char number[12];
    size_t idx = 0;
    size_t len;
    scpi_bool_t start = TRUE;
    const char * text;

    /* the command can be in a subtable with more prefixes */
    if ((command != syntax->command)
            || (findCommand(path, &found, syntax->header, syntax->len, numbers, SYNTAX_NUMBERS, -1) != MATCH_OK)) {
        return FALSE;
    }

    SCPI_ResultCharacters(syntax->context, "\"", 1);
    for (; path; path = SUBTABLE(path)) {
        text = path->pattern;
        while (*text != '\0') {
            if (start && (*text != '[')) {
                start = FALSE;
                if (*text == ':') {
                    text++;
                    continue;
                }
            }
            if (*text == '#') {
                if ((idx < SYNTAX_NUMBERS) && (numbers[idx] >= 0)) {
                    len = SCPI_Int32ToStr(numbers[idx], number, sizeof (number));
                    writeSyntax(syntax->context, number, len);
                } else {
                    writeSyntax(syntax->context, "[1]", 3);
                }
                idx++;
                text++;
            } else {
                len = start ? 1 : strcspn(text, "#");
                writeSyntax(syntax->context, text, len);
                text += len;
            }
        }
    }
    if (command->syntax) {
        writeSyntax(syntax->context, " ", 1);
        for (text = command->syntax; *text != '\0'; text += len) {
            /* IEEE 488.2 8.7.8: a quote inside of the string is doubled */
            if (*text == '"') {
                writeSyntax(syntax->context, "\"", 1);
            }
            len = 1 + strcspn(text + 1, "\"");
            writeSyntax(syntax->context, text, len);
        }
    }
    writeSyntax(syntax->context, "\"", 1);
    return TRUE;
}

/**
 * SYSTem:HELP:SYNTax? <command_header>
 * SCPI-99 Vol.2 21.9.2
 * @param context
 * @return
 */
scpi_result_t SCPI_SystemHelpSyntaxQ(scpi_t * context) {
    scpi_parameter_t param;
    syntax_t syntax;

    if (!SCPI_Parameter(context, &param, TRUE)) {
        return SCPI_RES_ERR;
    }
    if ((param.type != SCPI_TOKEN_SINGLE_QUOTE_PROGRAM_DATA) && (param.type != SCPI_TOKEN_DOUBLE_QUOTE_PROGRAM_DATA)) {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
        return SCPI_RES_ERR;
    }

    syntax.context = context;
    syntax.command = NULL;
    syntax.header = param.ptr + 1;
    syntax.len = param.len - 2;
    if ((findCommand(context->cmdlist, &syntax.command, syntax.header, syntax.len, NULL, 0, 0) != MATCH_OK)
            || !visitCommands(context->cmdlist, writeCommandSyntax, &syntax)) {
        SCPI_ResultText(context, "");
    }
    return SCPI_RES_OK;
}

#endif /* USE_COMMAND_SYNTAX */
