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
 * @file   scanner_private.h
 *
 * @brief  Incremental scanner of program messages (doc/scpi.abnf)
 *
 * The scanner keeps no pointer to the input, scpiScan_Run gets the data
 * scanned so far and continues from scanner->pos. All positions are offsets
 * in these data. END ends the message: the scanner reports the last unit with
 * SCPI_MESSAGE_TERMINATION_END (an empty one if the message has already
 * ended) and starts a new message on the next input.
 */

#ifndef SCPI_SCANNER_PRIVATE_H
#define SCPI_SCANNER_PRIVATE_H

#include "scpi/types.h"
#include "utils_private.h"

#ifdef __cplusplus
extern "C" {
#endif

/* END (end of input without a terminator) as a scanner input */
#define SCPI_SCAN_EOF (-1)

    enum _scpi_scan_event_type_t {
        SCPI_SCAN_NONE,
        /* program data element complete: element_type, element_start,
         * element_end */
        SCPI_SCAN_ELEMENT,
        /* program message unit complete: the unit has header_*, data_start, elements */
        SCPI_SCAN_UNIT,
        /* string failed: feed the input again from pos */
        SCPI_SCAN_REWIND
    };
    typedef enum _scpi_scan_event_type_t scpi_scan_event_type_t;

    struct _scpi_scan_event_t {
        scpi_scan_event_type_t type;
        /* SCPI_SCAN_UNIT only */
        message_termination_t termination;
        scpi_bool_t valid;
    };
    typedef struct _scpi_scan_event_t scpi_scan_event_t;

    void scpiScan_Init(scpi_scanner_t * scanner, scpi_scan_unit_t * unit, size_t pos) LOCAL;
    void scpiScan_InitData(scpi_scanner_t * scanner, scpi_scan_unit_t * unit, size_t pos) LOCAL;
    void scpiScan_Run(scpi_scanner_t * scanner, scpi_scan_unit_t * unit, const char * data, size_t len, scpi_bool_t end, scpi_bool_t rewind, scpi_scan_event_t * event) LOCAL;
    void scpiScan_Element(char * data, size_t len, scpi_token_t * token) LOCAL;

#ifdef __cplusplus
}
#endif

#endif /* SCPI_SCANNER_PRIVATE_H */
