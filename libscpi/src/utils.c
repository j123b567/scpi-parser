/*-
 * BSD 2-Clause License
 *
 * Copyright (c) 2012-2018, Jan Breuer, Richard.hmm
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
 * @file   scpi_utils.c
 * @date   Thu Nov 15 10:58:45 UTC 2012
 *
 * @brief  Conversion routines and string manipulation routines
 *
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <float.h>

#include "utils_private.h"
#include "scpi/utils.h"
#include "scpi/constants.h"

#if HAVE_STRNCASECMP
#include <strings.h>
#endif


/**
 * Find the first occurrence in str of a character in set.
 * @param str
 * @param size
 * @param set
 * @return
 */
char * strnpbrk(const char *str, size_t size, const char *set) {
    const char *scanp;
    long c, sc;
    const char * strend = str + size;

    while ((strend != str) && ((c = *str++) != 0)) {
        for (scanp = set; (sc = *scanp++) != '\0';)
            if (sc == c)
                return ((char *) (str - 1));
    }
    return (NULL);
}

/**
 * Converts signed 32 bit integer value to string
 * @param val   integer value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @return number of bytes written to str (without '\0')
 */
size_t SCPI_Int32ToStr(int32_t val, char * str, size_t len) {
    return UInt64ToStrBaseSign((uint64_t) (int64_t) val, str, len, 10, TRUE);
}

/**
 * Converts unsigned 32 bit integer value to string in specific base
 * @param val   integer value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @param base  output base
 * @return number of bytes written to str (without '\0')
 */
size_t SCPI_UInt32ToStrBase(uint32_t val, char * str, size_t len, int8_t base) {
    return UInt64ToStrBaseSign(val, str, len, base, FALSE);
}

/**
 * Converts signed/unsigned 64 bit integer value to string in specific base
 * @param val   integer value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @param base  output base
 * @param sign
 * @return number of bytes written to str (without '\0')
 */
size_t UInt64ToStrBaseSign(uint64_t val, char * str, size_t len, int8_t base, scpi_bool_t sign) {
    size_t pos = 0;
    size_t end;
    size_t i;
    uint64_t x;

    if ((base != 2) && (base != 8) && (base != 16)) {
        base = 10;
        /* add sign for numbers in base 10 */
        if (sign && ((int64_t) val < 0)) {
            val = 0 - val;
            if (len > 0) {
                str[pos++] = '-';
            }
        }
    }

    end = pos;
    x = val;
    do {
        end++;
        x /= base;
    } while (x > 0);
    if (end < len) {
        str[end] = 0;
    }
    for (i = end; i-- > pos; val /= base) {
        if (i < len) {
            str[i] = "0123456789ABCDEF"[val % base];
        }
    }
    return end < len ? end : len;
}

/**
 * Converts signed 64 bit integer value to string
 * @param val   integer value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @return number of bytes written to str (without '\0')
 */
size_t SCPI_Int64ToStr(int64_t val, char * str, size_t len) {
    return UInt64ToStrBaseSign((uint64_t) val, str, len, 10, TRUE);
}

/**
 * Converts signed/unsigned 64 bit integer value to string in specific base
 * @param val   integer value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @param base  output base
 * @return number of bytes written to str (without '\0')
 */
size_t SCPI_UInt64ToStrBase(uint64_t val, char * str, size_t len, int8_t base) {
    return UInt64ToStrBaseSign(val, str, len, base, FALSE);
}

#if USE_IEEE754_NUMBERS
/* IEEE 754-2008 5.12.1 */
#define NAN_STR "NAN"
#define INFINITY_STR "INF"
#define NINFINITY_STR "-INF"
#define INFINITY_LIMIT INFINITY
#else
/* SCPI-99 7.2.1.4, 7.2.1.5 */
#define NAN_STR SCPI_STD_NAN_STR
#define INFINITY_STR SCPI_STD_INFINITY_STR
#define NINFINITY_STR SCPI_STD_NINFINITY_STR
#define INFINITY_LIMIT SCPI_STD_INFINITY
#endif

static scpi_bool_t outOfRangeToStr(double val, char * str, size_t len) {
    const char * text;

    if (SCPIDEFINE_isnan(val)) {
        text = NAN_STR;
    } else if (val >= INFINITY_LIMIT) {
        text = INFINITY_STR;
    } else if (val <= -INFINITY_LIMIT) {
        text = NINFINITY_STR;
    } else {
        return FALSE;
    }

    if (len > 0) {
        strncpy(str, text, len);
        str[len - 1] = '\0';
    }
    return TRUE;
}

/**
 * Converts float (32 bit) value to string, limited to SCPI range
 * (NaN as 9.91E+37, values beyond +/-9.9E+37 as +/-9.9E+37)
 * or full IEEE 754 range (NAN, INF, -INF) if USE_IEEE754_NUMBERS is 1
 * @param val   float value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @return number of bytes written to str (without '\0')
 */
size_t SCPI_FloatToStr(float val, char * str, size_t len) {
    if (!outOfRangeToStr(val, str, len)) {
        SCPIDEFINE_floatToStr(val, str, len);
    }
    return strlen(str);
}

/**
 * Converts double (64 bit) value to string, limited to SCPI range
 * (NaN as 9.91E+37, values beyond +/-9.9E+37 as +/-9.9E+37)
 * or full IEEE 754 range (NAN, INF, -INF) if USE_IEEE754_NUMBERS is 1
 * @param val   double value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @return number of bytes written to str (without '\0')
 */
size_t SCPI_DoubleToStr(double val, char * str, size_t len) {
    if (!outOfRangeToStr(val, str, len)) {
        SCPIDEFINE_doubleToStr(val, str, len);
    }
    return strlen(str);
}

/**
 * Converts double (64 bit) value to string with selected number of significant
 * digits, limited to SCPI range as SCPI_DoubleToStr
 * @param val   double value
 * @param str   converted textual representation
 * @param len   string buffer length
 * @param digits    number of significant digits, at least 1, limited to the
 *                  maximum of the conversion function
 * @return number of bytes written to str (without '\0')
 */
size_t doubleToStrN(double val, char * str, size_t len, unsigned int digits) {
    if (digits > 17) {
        digits = 17;
    }
#if !USE_IEEE754_NUMBERS
    /* 1E+38 is out of range */
    if (digits < 2 && fabs(val) >= 9.5e37) {
        digits = 2;
    }
#endif
    if (!outOfRangeToStr(val, str, len)) {
        SCPIDEFINE_doubleToStrN(val, str, len, digits);
    }
    return strlen(str);
}

static const double powers_of_ten[] = {
    1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
    1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
};

/**
 * Parse decimal numeric string
 * @param str   string value
 * @param len   string length
 * @param decimal   the number
 * @return      number of bytes used in string, 0 if there is no number
 */
size_t strToDecimal(const char * str, size_t len, scpi_decimal_t * decimal) {
    const uint64_t max = (uint64_t) -1;
    size_t i;
    size_t end;
    size_t digits = 0;
    scpi_bool_t fraction = FALSE;
    scpi_bool_t exponent_negative = FALSE;

    memset(decimal, 0, sizeof (*decimal));

    i = skipWhitespace(str, len);
    if (i < len && (str[i] == '+' || str[i] == '-')) {
        decimal->negative = str[i] == '-';
        i++;
    }
    for (; i < len; i++) {
        if (str[i] == '.' && !fraction) {
            fraction = TRUE;
            decimal->mantissa_len++;
        } else if (str[i] >= '0' && str[i] <= '9') {
            unsigned int digit = str[i] - '0';
            digits++;
            if (digit || decimal->mantissa_len) {
                decimal->mantissa_len++;
            }
            if (!decimal->next_digit && decimal->mantissa > (max - digit) / 10) {
                decimal->next_digit = str[i];
            }
            if (!decimal->next_digit) {
                decimal->mantissa = decimal->mantissa * 10 + digit;
                decimal->exponent -= fraction;
            } else {
                decimal->exponent += !fraction;
            }
        } else {
            break;
        }
    }
    if (digits == 0) {
        return 0;
    }
    end = i;

    i += skipWhitespace(str + i, len - i);
    if (i < len && (str[i] == 'e' || str[i] == 'E')) {
        i++;
        i += skipWhitespace(str + i, len - i);
        if (i < len && (str[i] == '+' || str[i] == '-')) {
            exponent_negative = str[i] == '-';
            i++;
        }
        for (; i < len && str[i] >= '0' && str[i] <= '9'; i++) {
            if (decimal->exponent_value < 100000) {
                decimal->exponent_value = decimal->exponent_value * 10 + (str[i] - '0');
            }
            end = i + 1;
        }
        decimal->exponent += exponent_negative ? -decimal->exponent_value : decimal->exponent_value;
    }
    return end;
}

/**
 * Convert decimal number to integer, rounded to nearest, half away from zero
 * @param decimal
 * @param magnitude absolute value of the result
 * @return FALSE if the magnitude does not fit to 64 bits
 */
scpi_bool_t decimalToUInt64(const scpi_decimal_t * decimal, uint64_t * magnitude) {
    const uint64_t max = (uint64_t) -1;
    uint64_t result = decimal->mantissa;
    long exponent = decimal->exponent;
    scpi_bool_t round_up = (decimal->next_digit >= '5') && (exponent == 0);

    if (decimal->next_digit && exponent > 0) {
        return FALSE;
    }

    /* IEEE 488.2 7.7.2.4.2 */
    for (; exponent < 0 && (result || round_up); exponent++) {
        round_up = result % 10 >= 5;
        result /= 10;
    }
    for (; exponent > 0 && result; exponent--) {
        if (result > max / 10) {
            return FALSE;
        }
        result *= 10;
    }
    if (round_up && result++ == max) {
        return FALSE;
    }
    *magnitude = result;
    return TRUE;
}

/**
 * Convert decimal number to double
 * @param decimal
 * @return the number, infinity if it is out of range
 */
double decimalToDouble(const scpi_decimal_t * decimal) {
    uint64_t mantissa = decimal->mantissa;
    long exponent = decimal->exponent;
    double result;
    char buffer[32];
    size_t len;

    if (DBL_MANT_DIG >= 53 && mantissa <= ((uint64_t) 1 << 53) && exponent >= -22 && exponent <= 22) {
        result = (double) mantissa;
        if (exponent < 0) {
            result /= powers_of_ten[-exponent];
        } else {
            result *= powers_of_ten[exponent];
        }
    } else {
        len = UInt64ToStrBaseSign(mantissa, buffer, sizeof (buffer), 10, FALSE);
        buffer[len++] = 'e';
        SCPI_Int32ToStr((int32_t) exponent, buffer + len, sizeof (buffer) - len);
        result = strtod(buffer, NULL);
    }
    return decimal->negative ? -result : result;
}

/**
 * Round double to float
 * @param val
 * @return the number, infinity if it is out of range
 */
float doubleToFloat(double val) {
    /* FLT_MAX + 1/2 ulp, smaller values round to FLT_MAX */
    const double overflow = (double) FLT_MAX + ldexp(1.0, FLT_MAX_EXP - FLT_MANT_DIG - 1);

    if (fabs(val) >= overflow) {
        val = val > 0 ? HUGE_VAL : -HUGE_VAL;
    } else if (fabs(val) > FLT_MAX) {
        val = val > 0 ? FLT_MAX : -FLT_MAX;
    }
    return (float) val;
}

/**
 * Compare two strings with exact length
 * @param str1
 * @param len1
 * @param str2
 * @param len2
 * @return TRUE if len1==len2 and "len" characters of both strings are equal
 */
scpi_bool_t compareStr(const char * str1, size_t len1, const char * str2, size_t len2) {
    if (len1 != len2) {
        return FALSE;
    }

    if (SCPIDEFINE_strncasecmp(str1, str2, len2) == 0) {
        return TRUE;
    }

    return FALSE;
}

/* IEEE 488.2 7.4.1.2 */
scpi_bool_t isWhiteSpace(int c) {
    return (c >= 0 && c <= 0x20 && c != '\n') ? TRUE : FALSE;
}

/**
 * Count white spaces from the beggining
 * @param cmd - command
 * @param len - max search length
 * @return number of white spaces
 */
size_t skipWhitespace(const char * cmd, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        if (!isWhiteSpace(cmd[i])) {
            return i;
        }
    }
    return len;
}

static int isLower(char c) {
    return (c >= 'a') && (c <= 'z');
}

static char lowerCase(char c) {
    return ((c >= 'A') && (c <= 'Z')) ? (char) (c + ('a' - 'A')) : c;
}

static int isPatternSeparator(char c) {
    return (c == '\0') || (c == ':') || (c == '?') || (c == '[') || (c == ']');
}

/**
 * Match one keyword, its pattern is in format UPPERCASElowercase, with '#' for
 * a numeric suffix
 * @param pattern - moved after the keyword if it matches
 * @param str - moved after the keyword if it matches
 * @param end - end of str
 * @param num - numeric suffix if there is any and it fits int32_t, or NULL
 * @return MATCH_OK, MATCH_SUFFIX_OUT_OF_RANGE or MATCH_NONE
 */
static match_result_t matchKeyword(const char ** pattern, const char ** str, const char * end, int32_t * num) {
    match_result_t result = MATCH_OK;
    const char * p = *pattern;
    const char * s = *str;
    const char * digits;
    int32_t value = 0;
    int lower = 0;

    while ((s < end) && (lowerCase(*p) == lowerCase(*s))) {
        if (isPatternSeparator(*p) || (*p == '#')) {
            break;
        }
        lower |= isLower(*p);
        p++;
        s++;
    }
    if (!lower && isLower(*p)) {
        /* short form */
        while (!isPatternSeparator(*p) && (*p != '#')) {
            p++;
        }
    }
    digits = s;
    if (*p == '#') {
        p++;
        for (; (s < end) && isdigit((unsigned char) *s); s++) {
            if (value > (0x7FFFFFFFL - (*s - '0')) / 10) {
                result = MATCH_SUFFIX_OUT_OF_RANGE;
            } else {
                value = value * 10 + (*s - '0');
            }
        }
    }
    if ((p == *pattern) || !isPatternSeparator(*p) || ((s < end) && (*s != ':') && (*s != '?'))) {
        return MATCH_NONE;
    }
    if (num && (s > digits) && (result == MATCH_OK)) {
        *num = value;
    }
    *pattern = p;
    *str = s;
    return result;
}

/**
 * Match keyword and str. Pattern is in format UPPERCASElowercase
 * @param pattern
 * @param str
 * @param str_len
 * @param num - see matchKeyword
 * @return MATCH_OK, MATCH_SUFFIX_OUT_OF_RANGE or MATCH_NONE
 */
match_result_t matchPattern(const char * pattern, const char * str, size_t str_len, int32_t * num) {
    const char * end = str + str_len;
    match_result_t result = matchKeyword(&pattern, &str, end, num);

    return (*pattern || (str < end)) ? MATCH_NONE : result;
}

struct _match_t {
    /* command header without the first ':' */
    const char * start;
    const char * end;
    int32_t * numbers;
    size_t numbers_len;
    int32_t default_value;
    /* the only command to find, or NULL for any */
    const scpi_command_t * command;
    const scpi_command_t * found;
};
typedef struct _match_t match_t;

#if USE_COMMAND_SUBTABLES
#define SUBTABLE(command) ((command)->commands)
#else
#define SUBTABLE(command) ((const scpi_command_t *) NULL)
#endif

static match_result_t matchTable(match_t * m, const scpi_command_t * table, const char * cmd, size_t idx);

/**
 * Match the rest of a command, try both to use and to omit each optional part
 * @param m
 * @param table - table to continue with after the pattern, or NULL
 * @param pattern - rest of the pattern
 * @param cmd - rest of the command
 * @param idx - index of the next number
 * @param brackets - number of open brackets in the pattern before
 * @return see matchCommand
 */
static match_result_t matchRest(match_t * m, const scpi_command_t * table, const char * pattern, const char * cmd, size_t idx, int brackets) {
    match_result_t result = MATCH_OK;
    match_result_t match;
    int32_t num;

    for (;;) {
        switch (*pattern) {
            case '\0':
                if (table && (brackets == 0)) {
                    match = matchTable(m, table, cmd, idx);
                    return (match == MATCH_OK) ? result : match;
                }
                return ((cmd == m->end) && (brackets == 0)) ? result : MATCH_NONE;
            case '?':
                return (!table && (cmd + 1 == m->end) && (*cmd == '?') && (pattern[1] == '\0') && (brackets == 0)) ? result : MATCH_NONE;
            case ']':
                if (brackets == 0) {
                    return MATCH_NONE;
                }
                brackets--;
                pattern++;
                continue;
            case '[':
            {
                int open = 0;

                match = matchRest(m, table, pattern + 1, cmd, idx, brackets + 1);
                if (match != MATCH_NONE) {
                    return (match == MATCH_OK) ? result : match;
                }
                do {
                    if (*pattern == '[') {
                        open++;
                    } else if (*pattern == ']') {
                        open--;
                    } else if (*pattern == '#') {
                        if (idx < m->numbers_len) {
                            m->numbers[idx] = m->default_value;
                        }
                        idx++;
                    } else if (*pattern == '\0') {
                        return MATCH_NONE;
                    }
                    pattern++;
                } while (open > 0);
                continue;
            }
            case ':':
                pattern++;
                if (cmd != m->start) {
                    if ((cmd == m->end) || (*cmd != ':')) {
                        return MATCH_NONE;
                    }
                    cmd++;
                }
                break;
            default:
                break;
        }

        num = m->default_value;
        match = matchKeyword(&pattern, &cmd, m->end, &num);
        if (match == MATCH_NONE) {
            return MATCH_NONE;
        } else if (match == MATCH_SUFFIX_OUT_OF_RANGE) {
            result = match;
        }
        if (pattern[-1] == '#') {
            if (idx < m->numbers_len) {
                m->numbers[idx] = num;
            }
            idx++;
        }
    }
}

/**
 * Find the first command of the table which matches the rest of a command
 * @param m
 * @param table
 * @param cmd - rest of the command
 * @param idx - index of the next number
 * @return see matchCommand
 */
static match_result_t matchTable(match_t * m, const scpi_command_t * table, const char * cmd, size_t idx) {
    match_result_t result = MATCH_NONE;
    match_result_t match;
    const char * first = cmd + ((cmd < m->end) && (*cmd == ':'));
    char letter = (first < m->end) ? *first : '\0';

    for (; table->pattern != NULL; table++) {
        if (m->command && (m->command != table) && !SUBTABLE(table)) {
            continue;
        }
        /* skip most of other commands quickly, letters differ in low 5 bits */
        if ((table->pattern[0] != '[') && ((table->pattern[table->pattern[0] == ':'] ^ letter) & 0x1f)) {
            continue;
        }
        match = matchRest(m, SUBTABLE(table), table->pattern, cmd, idx, 0);
        if (match == MATCH_OK) {
            if (!SUBTABLE(table)) {
                m->found = table;
            }
            return MATCH_OK;
        } else if (match != MATCH_NONE) {
            result = match;
        }
    }
    return result;
}

static void initMatch(match_t * m, const char * cmd, size_t len, int32_t *numbers, size_t numbers_len, int32_t default_value) {
    m->end = cmd + len;
    /* ":*IDN?" is an error */
    if ((len > 1) && (cmd[0] == ':') && (cmd[1] != '*')) {
        cmd++;
    }
    m->start = cmd;
    m->numbers = numbers;
    m->numbers_len = numbers ? numbers_len : 0;
    m->default_value = default_value;
    m->command = NULL;
}

/**
 * Find command in the table of commands
 * @param table
 * @param command - in: the only command to find, or NULL for any,
 *                  out: the found command if the result is MATCH_OK
 * @param cmd - command header
 * @param len - length of cmd
 * @return see matchCommand
 */
match_result_t findCommand(const scpi_command_t * table, const scpi_command_t ** command, const char * cmd, size_t len, int32_t *numbers, size_t numbers_len, int32_t default_value) {
    match_t m;
    match_result_t result = MATCH_NONE;

    initMatch(&m, cmd, len, numbers, numbers_len, default_value);
    m.command = *command;
    if (len > 0) {
        result = matchTable(&m, table, m.start, 0);
    }
    if (result == MATCH_OK) {
        *command = m.found;
    }
    return result;
}

/**
 * Compare pattern and command
 * @param pattern eg. [:MEASure]:VOLTage:DC?
 * @param cmd - command
 * @param len - length of cmd
 * @return MATCH_OK if pattern matches, MATCH_SUFFIX_OUT_OF_RANGE if it matches
 *         except a numeric suffix out of range, MATCH_NONE otherwise
 */
match_result_t matchCommand(const char * pattern, const char * cmd, size_t len, int32_t *numbers, size_t numbers_len, int32_t default_value) {
    match_t m;

    initMatch(&m, cmd, len, numbers, numbers_len, default_value);
    return (len == 0) ? MATCH_NONE : matchRest(&m, NULL, pattern, m.start, 0, 0);
}

/**
 * Compose command from previous command anc current command
 *
 * @param prev pointer to previous command
 * @param current pointer of current command
 *
 * prev and current should be in the same memory buffer
 */
scpi_bool_t composeCompoundCommand(const scpi_token_t * prev, scpi_token_t * current) {
    size_t i;

    /* Invalid input */
    if (current == NULL || current->ptr == NULL || current->len == 0)
        return FALSE;

    /* no previous command - nothing to do*/
    if (prev->ptr == NULL || prev->len == 0)
        return TRUE;

    /* Common command or command root - nothing to do */
    if (current->ptr[0] == '*' || current->ptr[0] == ':')
        return TRUE;

    /* Previsou command was common command - nothing to do */
    if (prev->ptr[0] == '*')
        return TRUE;

    /* Find last occurence of ':' */
    for (i = prev->len; i > 0; i--) {
        if (prev->ptr[i - 1] == ':') {
            break;
        }
    }

    /* Previous command was simple command - nothing to do*/
    if (i == 0)
        return TRUE;

    current->ptr -= i;
    current->len += i;
    memmove(current->ptr, prev->ptr, i);
    return TRUE;
}



#if !HAVE_STRNLEN
/* use FreeBSD strnlen */

/*-
 * Copyright (c) 2009 David Schultz <das@FreeBSD.org>
 * All rights reserved.
 */
size_t
BSD_strnlen(const char *s, size_t maxlen) {
    size_t len;

    for (len = 0; len < maxlen; len++, s++) {
        if (!*s)
            break;
    }
    return (len);
}
#endif

#if !HAVE_STRNCASECMP && !HAVE_STRNICMP

int OUR_strncasecmp(const char *s1, const char *s2, size_t n) {
    unsigned char c1, c2;

    for (; n != 0; n--) {
        c1 = tolower((unsigned char) *s1++);
        c2 = tolower((unsigned char) *s2++);
        if (c1 != c2) {
            return c1 - c2;
        }
        if (c1 == '\0') {
            return 0;
        }
    }
    return 0;
}
#endif

#if USE_MEMORY_ALLOCATION_FREE && !HAVE_STRNDUP
char *OUR_strndup(const char *s, size_t n) {
    size_t len = SCPIDEFINE_strnlen(s, n);
    char * result = malloc(len + 1);
    if (!result) {
        return NULL;
    }
    memcpy(result, s, len);
    result[len] = '\0';
    return result;
}
#endif

#if USE_DEVICE_DEPENDENT_ERROR_INFORMATION && !USE_MEMORY_ALLOCATION_FREE

/**
 * Initialize heap structure
 * @param heap - pointer to manual allocated heap buffer
 * @param error_info_heap - buffer for the heap
 * @param error_info_heap_length - length of the heap
 */
void scpiheap_init(scpi_error_info_heap_t * heap, char * error_info_heap, size_t error_info_heap_length)
{
    heap->data = error_info_heap;
    heap->wr = 0;
    heap->size = error_info_heap_length;
    heap->count = heap->size;
    memset(heap->data, 0, heap->size);
}

/**
 * Duplicate string if "strdup" ("malloc/free") not supported on system.
 * Allocate space in heap if it possible
 *
 * @param heap - pointer to manual allocated heap buffer
 * @param s - current pointer of duplication string
 * @return - pointer of duplicated string or NULL, if duplicate is not possible.
 */
char * scpiheap_strndup(scpi_error_info_heap_t * heap, const char *s, size_t n) {
    if (!s || !heap || !heap->size) {
        return NULL;
    }

    if (heap->data[heap->wr] != '\0') {
        return NULL;
    }

    if (*s == '\0' || n == 0) {
        return NULL;
    }

    size_t len = SCPIDEFINE_strnlen(s, n) + 1; /* additional '\0' at end */
    if (len > heap->count) {
        return NULL;
    }
    const char * ptrs = s;
    char * head = &heap->data[heap->wr];
    size_t rem = heap->size - (&heap->data[heap->wr] - heap->data);

    if (len >= rem) {
        size_t part = len - 1 < rem ? len - 1 : rem;
        memcpy(&heap->data[heap->wr], s, part);
        len = len - rem;
        ptrs += part;
        heap->wr = 0;
        heap->count -= rem;
    }

    if (len > 0) {
        memcpy(&heap->data[heap->wr], ptrs, len - 1);
    }
    heap->wr += len;
    heap->count -= len;

    /* ensure '\0' a the end */
    if (heap->wr > 0) {
        heap->data[heap->wr - 1] = '\0';
    } else {
        heap->data[heap->size - 1] = '\0';
    }
    return head;
}

/**
 * Return pointers and lengths two parts of string in the circular buffer from heap
 *
 * @param heap - pointer to manual allocated heap buffer
 * @param s - pointer of duplicate string.
 * @return len1 - lenght of first part of string.
 * @return s2 - pointer of second part of string, if string splited .
 * @return len2 - lenght of second part of string.
 */
scpi_bool_t scpiheap_get_parts(scpi_error_info_heap_t * heap, const char * s, size_t * len1, const char ** s2, size_t * len2) {
    if (!heap || !s || !len1 || !s2 || !len2) {
        return FALSE;
    }

    if (*s == '\0') {
        return FALSE;
    }

    *len1 = 0;
    size_t rem = heap->size - (s - heap->data);
    *len1 = SCPIDEFINE_strnlen(s, rem);

    if (&s[*len1 - 1] == &heap->data[heap->size - 1]) {
        *s2 = heap->data;
        *len2 = SCPIDEFINE_strnlen(*s2, heap->size);
    } else {
        *s2 = NULL;
        *len2 = 0;
    }
    return TRUE;
}

/**
 * Frees space in heap, if "malloc/free" not supported on system, or nothing.
 *
 * @param heap - pointer to manual allocated heap buffer
 * @param s - pointer of duplicate string
 * @param rollback - backward write pointer in heap
 */
void scpiheap_free(scpi_error_info_heap_t * heap, char * s, scpi_bool_t rollback) {

    if (!s) return;

    char * data_add;
    size_t len[2];

    if (!scpiheap_get_parts(heap, s, &len[0], (const char **)&data_add, &len[1])) return;

    if (data_add) {
        len[1]++;
        memset(data_add, 0, len[1]);
        heap->count += len[1];
    } else {
        len[0]++;
    }
    memset(s, 0, len[0]);
    heap->count += len[0];
    if (heap->count == heap->size) {
        heap->wr = 0;
        return;
    }
    if (rollback) {
        size_t rb = len[0] + len[1];
        if (rb > heap->wr) {
            heap->wr += heap->size;
        }
        heap->wr -= rb;
    }
}

#endif

static double scaleByPowerOfTen(double val, int exponent) {
    while (exponent > 22) {
        val *= powers_of_ten[22];
        exponent -= 22;
    }
    while (exponent < -22) {
        val /= powers_of_ten[22];
        exponent += 22;
    }
    return exponent < 0 ? val / powers_of_ten[-exponent] : val * powers_of_ten[exponent];
}

/**
 * Write prec significant digits of non-negative val to buf
 * @return position of the decimal point relative to the first digit
 */
static int toDecimalDigits(double val, int prec, char * buf) {
    uint64_t digits;
    uint64_t limit = 1;
    int exponent;
    int i;

    for (i = 0; i < prec; i++) {
        limit *= 10;
    }

    if (val == 0) {
        memset(buf, '0', prec);
        buf[prec] = '\0';
        return 0;
    }

    frexp(val, &exponent);
    exponent = (int) floor((exponent - 1) * 0.30102999566398120);
    digits = (uint64_t) (scaleByPowerOfTen(val, prec - 1 - exponent) + 0.5);
    if (digits >= limit) {
        exponent++;
        digits = (uint64_t) (scaleByPowerOfTen(val, prec - 1 - exponent) + 0.5);
        if (digits >= limit) {
            digits /= 10;
            exponent++;
        }
    }

    for (i = prec - 1; i >= 0; i--) {
        buf[i] = (char) ('0' + digits % 10);
        digits /= 10;
    }
    buf[prec] = '\0';
    return exponent + 1;
}

#define SCPI_DTOSTRE_BUFFER_SIZE 32

char * SCPI_dtostre(double __val, char * __s, size_t __ssize, unsigned char __prec, unsigned char __flags) {
    char buffer[SCPI_DTOSTRE_BUFFER_SIZE];

    int sign = SCPIDEFINE_signbit(__val);
    char * s = buffer;
    int decpt;

    if (__prec < 1) {
        __prec = 1;
    } else if (__prec > 15) {
        __prec = 15;
    }

    if (sign) {
        __val = -__val;
        s[0] = '-';
        s++;
    } else if (!SCPIDEFINE_isnan(__val)) {
        if (SCPI_DTOSTRE_PLUS_SIGN & __flags) {
            s[0] = '+';
            s++;
        } else if (SCPI_DTOSTRE_ALWAYS_SIGN & __flags) {
            s[0] = ' ';
            s++;
        }
    }

    if (!SCPIDEFINE_isfinite(__val)) {
        if (SCPIDEFINE_isnan(__val)) {
            strcpy(s, (__flags & SCPI_DTOSTRE_UPPERCASE) ? "NAN" : "nan");
        } else {
            strcpy(s, (__flags & SCPI_DTOSTRE_UPPERCASE) ? "INF" : "inf");
        }
        strncpy(__s, buffer, __ssize);
        __s[__ssize - 1] = '\0';
        return __s;
    }

    decpt = toDecimalDigits(__val, __prec, s);
    if (decpt > 1 && decpt <= __prec) {
        memmove(s + decpt + 1, s + decpt, __prec + 1 - decpt);
        s[decpt] = '.';
        decpt = 0;
    } else if (decpt > -4 && decpt <= 0) {
        decpt = -decpt + 1;
        memmove(s + decpt + 1, s, __prec + 1);
        memset(s, '0', decpt + 1);
        s[1] = '.';
        decpt = 0;
    } else {
        memmove(s + 2, s + 1, __prec + 1);
        s[1] = '.';
        decpt--;
    }

    s = &s[strlen(s) - 1];
    while (s[0] == '0') {
        s[0] = 0;
        s--;
    }
    if (s[0] == '.') {
        s[0] = 0;
        s--;
    }

    if (decpt != 0) {
        s++;
        s[0] = (__flags & SCPI_DTOSTRE_UPPERCASE) ? 'E' : 'e';
        s++;
        if (decpt != 0) {
            if (decpt > 0) {
                s[0] = '+';
            }
            if (decpt < 0) {
                s[0] = '-';
                decpt = -decpt;
            }
            s++;
        }
        UInt64ToStrBaseSign(decpt, s, 5, 10, 0);
        if (s[1] == 0) {
            s[2] = s[1];
            s[1] = s[0];
            s[0] = '0';
        }
    }

    strncpy(__s, buffer, __ssize);
    __s[__ssize - 1] = '\0';
    return __s;
}

/**
 * Get native CPU endiannes
 * @return
 */
scpi_array_format_t SCPI_GetNativeFormat(void) {

    union {
        uint32_t i;
        char c[4];
    } bint = {0x01020304};

    return bint.c[0] == 1 ? SCPI_FORMAT_BIGENDIAN : SCPI_FORMAT_LITTLEENDIAN;
}

/**
 * Swap 16bit number
 * @param val
 * @return
 */
uint16_t SCPI_Swap16(uint16_t val) {
    return ((val & 0x00FF) << 8) |
            ((val & 0xFF00) >> 8);
}

/**
 * Swap 32bit number
 * @param val
 * @return
 */
uint32_t SCPI_Swap32(uint32_t val) {
    return ((val & 0x000000FFul) << 24) |
            ((val & 0x0000FF00ul) << 8) |
            ((val & 0x00FF0000ul) >> 8) |
            ((val & 0xFF000000ul) >> 24);
}

/**
 * Swap 64bit number
 * @param val
 * @return
 */
uint64_t SCPI_Swap64(uint64_t val) {
    return ((val & 0x00000000000000FFull) << 56) |
            ((val & 0x000000000000FF00ull) << 40) |
            ((val & 0x0000000000FF0000ull) << 24) |
            ((val & 0x00000000FF000000ull) << 8) |
            ((val & 0x000000FF00000000ull) >> 8) |
            ((val & 0x0000FF0000000000ull) >> 24) |
            ((val & 0x00FF000000000000ull) >> 40) |
            ((val & 0xFF00000000000000ull) >> 56);
}
