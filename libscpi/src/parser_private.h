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
 * @file   parser_private.h
 * 
 * @brief  SCPI Parser private definitions
 * 
 * 
 */

#ifndef SCPI_PARSER_PRIVATE_H
#define	SCPI_PARSER_PRIVATE_H

#include "scpi/types.h"
#include "utils_private.h"

#ifdef	__cplusplus
extern "C" {
#endif

    scpi_bool_t paramToDecimal(scpi_t * context, const scpi_parameter_t * parameter, scpi_decimal_t * decimal) LOCAL;
    size_t produceResultArrayBinary(scpi_t * context, const void * array, size_t count, size_t item_size, scpi_array_format_t format) LOCAL;

    /* format.c */
    scpi_bool_t convertNumber(const void * src, scpi_data_type_t src_type, size_t src_size, void * dst, scpi_data_type_t dst_type, size_t dst_size) LOCAL;
    scpi_bool_t isBlockType(scpi_data_type_t type) LOCAL;
    size_t resultArraySelected(scpi_t * context, const void * array, size_t count, scpi_data_type_t type, size_t item_size) LOCAL;
    void formatReset(scpi_t * context) LOCAL;

#ifdef	__cplusplus
}
#endif

#endif	/* SCPI_PARSER_PRIVATE_H */

