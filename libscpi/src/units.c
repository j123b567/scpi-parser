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
 * @file   scpi_units.c
 * @date   Thu Nov 15 10:58:45 UTC 2012
 *
 * @brief  SCPI units
 *
 *
 */

#include <math.h>
#include <string.h>
#include "scpi/parser.h"
#include "scpi/units.h"
#include "scpi/constants.h"
#include "utils_private.h"
#include "scpi/utils.h"
#include "scpi/error.h"


struct _unit_multiplier_t {
    const char * name;
    int exponent;
    double mult;
};
typedef struct _unit_multiplier_t unit_multiplier_t;

/*
 * multipliers IEEE 488.2-1992 tab 7-2
 */
static const unit_multiplier_t unit_multipliers[] = {
    {"EX", 18, 1e18},
    {"PE", 15, 1e15},
    {"T", 12, 1e12},
    {"G", 9, 1e9},
    {"MA", 6, 1e6},
    {"K", 3, 1e3},
    {"M", -3, 1e-3},
    {"U", -6, 1e-6},
    {"N", -9, 1e-9},
    {"P", -12, 1e-12},
    {"F", -15, 1e-15},
    {"A", -18, 1e-18},
    {NULL, 0, 0},
};

static const unit_multiplier_t no_multiplier = {"", 0, 1};

/*
 * units definition IEEE 488.2-1992 tab 7-1
 * The first match with a multiplier is used: V is before EV, so PEV is PE and V
 */
const scpi_unit_def_t scpi_units_def[] = {
#if USE_UNITS_ANGLE
    /* Angle */
    {/* name */ "DEG", /* unit */ SCPI_UNIT_DEGREE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "GON", /* unit */ SCPI_UNIT_GRADE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "MNT", /* unit */ SCPI_UNIT_DEGREE, /* mult */ 1. / 60., /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "RAD", /* unit */ SCPI_UNIT_RADIAN, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "SEC", /* unit */ SCPI_UNIT_DEGREE, /* mult */ 1. / 3600., /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "REV", /* unit */ SCPI_UNIT_REVOLUTION, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "SR", /* unit */ SCPI_UNIT_STERADIAN, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#endif /* USE_UNITS_ANGLE */

#if USE_UNITS_ELECTRIC
    /* Electric - capacitance */
    {/* name */ "F", /* unit */ SCPI_UNIT_FARAD, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Electric - current */
    {/* name */ "A", /* unit */ SCPI_UNIT_AMPER, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Electric - potential */
    {/* name */ "V", /* unit */ SCPI_UNIT_VOLT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Electric - resistance */
    {/* name */ "OHM", /* unit */ SCPI_UNIT_OHM, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_MEGA},

    /* Inductance */
    {/* name */ "H", /* unit */ SCPI_UNIT_HENRY, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#endif /* USE_UNITS_ELECTRIC */

#if USE_UNITS_PARTICLES
    /* Absorbet dose */
    {/* name */ "GY", /* unit */ SCPI_UNIT_GRAY, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Activity of radionuclide */
    {/* name */ "BQ", /* unit */ SCPI_UNIT_BECQUEREL, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Amount of substance */
    {/* name */ "MOL", /* unit */ SCPI_UNIT_MOLE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Dose equivalent */
    {/* name */ "SV", /* unit */ SCPI_UNIT_SIEVERT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Energy */
    {/* name */ "EV", /* unit */ SCPI_UNIT_ELECTRONVOLT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Mass */
    {/* name */ "U", /* unit */ SCPI_UNIT_ATOMIC_MASS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_PARTICLES */

#if USE_UNITS_ELECTRIC_CHARGE_CONDUCTANCE
    /* Electric - charge */
    {/* name */ "C", /* unit */ SCPI_UNIT_COULOMB, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Electric - conductance */
    {/* name */ "SIE", /* unit */ SCPI_UNIT_SIEMENS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#endif /* USE_UNITS_ELECTRIC_CHARGE_CONDUCTANCE */

#if USE_UNITS_ENERGY_FORCE_MASS
    /* Energy */
    {/* name */ "J", /* unit */ SCPI_UNIT_JOULE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Force */
    {/* name */ "N", /* unit */ SCPI_UNIT_NEWTON, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Pressure */
    {/* name */ "ATM", /* unit */ SCPI_UNIT_ATMOSPHERE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "INHG", /* unit */ SCPI_UNIT_INCH_OF_MERCURY, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "MMHG", /* unit */ SCPI_UNIT_MM_OF_MERCURY, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},

    {/* name */ "TORR", /* unit */ SCPI_UNIT_TORT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "BAR", /* unit */ SCPI_UNIT_BAR, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    {/* name */ "PAL", /* unit */ SCPI_UNIT_PASCAL, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Viscosity kinematic */
    {/* name */ "ST", /* unit */ SCPI_UNIT_STROKES, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},

    /* Viscosity dynamic */
    {/* name */ "P", /* unit */ SCPI_UNIT_POISE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Viscosity dynamic */
    {/* name */ "L", /* unit */ SCPI_UNIT_LITER, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Mass */
    {/* name */ "G", /* unit */ SCPI_UNIT_KILOGRAM, /* mult */ 1e-3, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "KG", /* unit */ SCPI_UNIT_KILOGRAM, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "TNE", /* unit */ SCPI_UNIT_KILOGRAM, /* mult */ 1000, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_ENERGY_FORCE_MASS */

#if USE_UNITS_FREQUENCY
    /* Frequency */
    {/* name */ "HZ", /* unit */ SCPI_UNIT_HERTZ, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_MEGA},
#endif /* USE_UNITS_FREQUENCY */

#if USE_UNITS_DISTANCE
    /* Length */
    {/* name */ "ASU", /* unit */ SCPI_UNIT_ASTRONOMIC_UNIT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "PRS", /* unit */ SCPI_UNIT_PARSEC, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#if USE_UNITS_IMPERIAL
    {/* name */ "IN", /* unit */ SCPI_UNIT_INCH, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "FT", /* unit */ SCPI_UNIT_FOOT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "MI", /* unit */ SCPI_UNIT_MILE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "NAMI", /* unit */ SCPI_UNIT_NAUTICAL_MILE, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_IMPERIAL */

    {/* name */ "M", /* unit */ SCPI_UNIT_METER, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#endif /* USE_UNITS_DISTANCE */

#if USE_UNITS_LIGHT
    /* Illuminance */
    {/* name */ "LX", /* unit */ SCPI_UNIT_LUX, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Luminous flux */
    {/* name */ "LM", /* unit */ SCPI_UNIT_LUMEN, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Luminous intensity */
    {/* name */ "CD", /* unit */ SCPI_UNIT_CANDELA, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#endif /* USE_UNITS_LIGHT */

#if USE_UNITS_MAGNETIC
    /* Magnetic flux */
    {/* name */ "WB", /* unit */ SCPI_UNIT_WEBER, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},

    /* Magnetic induction */
    {/* name */ "T", /* unit */ SCPI_UNIT_TESLA, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#if !(USE_UNITS_DISTANCE && USE_UNITS_IMPERIAL)
    /* not femtotesla, FT is foot */
    {/* name */ "FT", /* unit */ SCPI_UNIT_FOOT, /* mult */ 0, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif
#endif /* USE_UNITS_MAGNETIC */

#if USE_UNITS_POWER
    /* Power */
    {/* name */ "W", /* unit */ SCPI_UNIT_WATT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "DBM", /* unit */ SCPI_UNIT_DBM, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "DBMW", /* unit */ SCPI_UNIT_DBM, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_POWER  */

#if USE_UNITS_AMPLITUDE
    /* Logarithmic amplitude and power, SCPI-99 Vol.1 7.5.1, IEEE 488.2 7.7.3.4.2 */
#if USE_UNITS_ELECTRIC
    {/* name */ "DBV", /* unit */ SCPI_UNIT_DBV, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
    {/* name */ "DBA", /* unit */ SCPI_UNIT_DBA, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
#endif /* USE_UNITS_ELECTRIC */
#if USE_UNITS_POWER
    {/* name */ "DBW", /* unit */ SCPI_UNIT_DBM, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_POWER},
#endif /* USE_UNITS_POWER */

#if USE_UNITS_ELECTRIC
    /* Peak, peak-to-peak and RMS amplitude, SCPI-99 Vol.1 7.5.1 */
    {/* name */ "VPK", /* unit */ SCPI_UNIT_VOLT_PK, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "VPP", /* unit */ SCPI_UNIT_VOLT_PP, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "VRMS", /* unit */ SCPI_UNIT_VOLT_RMS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "APK", /* unit */ SCPI_UNIT_AMPER_PK, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "APP", /* unit */ SCPI_UNIT_AMPER_PP, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "ARMS", /* unit */ SCPI_UNIT_AMPER_RMS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "DBVPK", /* unit */ SCPI_UNIT_DBV_PK, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
    {/* name */ "DBVPP", /* unit */ SCPI_UNIT_DBV_PP, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
    {/* name */ "DBVRMS", /* unit */ SCPI_UNIT_DBV_RMS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
    {/* name */ "DBAPK", /* unit */ SCPI_UNIT_DBA_PK, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
    {/* name */ "DBAPP", /* unit */ SCPI_UNIT_DBA_PP, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
    {/* name */ "DBARMS", /* unit */ SCPI_UNIT_DBA_RMS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE},
#endif /* USE_UNITS_ELECTRIC */
#endif /* USE_UNITS_AMPLITUDE */

#if USE_UNITS_RATIO
    /* Ratio */
    {/* name */ "DB", /* unit */ SCPI_UNIT_DECIBEL, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "PCT", /* unit */ SCPI_UNIT_UNITLESS, /* mult */ 1e-2, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "PPM", /* unit */ SCPI_UNIT_UNITLESS, /* mult */ 1e-6, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_RATIO */

#if USE_UNITS_TEMPERATURE
    /* Temperature */
    {/* name */ "CEL", /* unit */ SCPI_UNIT_CELSIUS, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#if USE_UNITS_IMPERIAL
    {/* name */ "FAR", /* unit */ SCPI_UNIT_FAHRENHEIT, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_IMPERIAL */
    {/* name */ "K", /* unit */ SCPI_UNIT_KELVIN, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
#endif /* USE_UNITS_TEMPERATURE */

#if USE_UNITS_TIME
    /* Time */
    {/* name */ "S", /* unit */ SCPI_UNIT_SECOND, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_ALL},
    {/* name */ "MIN", /* unit */ SCPI_UNIT_SECOND, /* mult */ 60, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "HR", /* unit */ SCPI_UNIT_SECOND, /* mult */ 3600, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "D", /* unit */ SCPI_UNIT_DAY, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
    {/* name */ "ANN", /* unit */ SCPI_UNIT_YEAR, /* mult */ 1, /* multipliers */ SCPI_UNIT_MULTIPLIERS_NONE},
#endif /* USE_UNITS_TIME */

    SCPI_UNITS_LIST_END,
};

/*
 * Special number values definition
 */
const scpi_choice_def_t scpi_special_numbers_def[] = {
    {/* name */ "MINimum", /* type */ SCPI_NUM_MIN},
    {/* name */ "MAXimum", /* type */ SCPI_NUM_MAX},
    {/* name */ "DEFault", /* type */ SCPI_NUM_DEF},
    {/* name */ "UP", /* type */ SCPI_NUM_UP},
    {/* name */ "DOWN", /* type */ SCPI_NUM_DOWN},
    {/* name */ "NAN", /* type */ SCPI_NUM_NAN},
    {/* name */ "INFinity", /* type */ SCPI_NUM_INF},
    {/* name */ "NINFinity", /* type */ SCPI_NUM_NINF},
    {/* name */ "AUTO", /* type */ SCPI_NUM_AUTO},
    SCPI_CHOICE_LIST_END,
};

/**
 * Convert string describing unit to its representation
 * @param units units patterns
 * @param unit text representation of unknown unit
 * @param len length of text representation
 * @return pointer of related unit definition or NULL
 */
static const scpi_unit_def_t * translateUnit(const scpi_unit_def_t * units, const char * unit, size_t len) {
    int i;

    if (units == NULL) {
        return NULL;
    }

    for (i = 0; units[i].name != NULL; i++) {
        if (compareStr(unit, len, units[i].name, strlen(units[i].name))) {
            return &units[i];
        }
    }

    return NULL;
}

static scpi_bool_t isDecibel(const scpi_unit_def_t * unit) {
    return (unit->multipliers == SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE) || (unit->multipliers == SCPI_UNIT_MULTIPLIERS_DB_POWER);
}

/**
 * Find unit with a multiplier, e.g. MV, or DBUV for DBV
 * @param units units patterns
 * @param unit text representation of unknown unit
 * @param len length of text representation
 * @param multiplier multiplier found before the unit
 * @return pointer of related unit definition or NULL
 */
static const scpi_unit_def_t * translateMultipliedUnit(const scpi_unit_def_t * units, const char * unit, size_t len, const unit_multiplier_t ** multiplier) {
    const unit_multiplier_t * m;
    size_t mult_len;
    size_t name_len;
    size_t start;

    if (units == NULL) {
        return NULL;
    }

    for (; units->name != NULL; units++) {
        name_len = strlen(units->name);
        if ((units->multipliers == SCPI_UNIT_MULTIPLIERS_NONE) || (len <= name_len)) {
            continue;
        }
        mult_len = len - name_len;
        /* IEEE 488.2 7.7.3.4.2: the multiplier is after DB */
        start = isDecibel(units) ? 2 : 0;
        if (!compareStr(unit, start, units->name, start)
                || !compareStr(unit + start + mult_len, name_len - start, units->name + start, name_len - start)) {
            continue;
        }
        for (m = unit_multipliers; m->name != NULL; m++) {
            if (compareStr(unit + start, mult_len, m->name, strlen(m->name))) {
                *multiplier = m;
                return units;
            }
        }
    }

    return NULL;
}

/**
 * Convert unit definition to string
 * @param units units definitions (patterns)
 * @param unit type of unit
 * @return string representation of unit
 */
static const char * translateUnitInverse(const scpi_unit_def_t * units, const scpi_unit_t unit) {
    int i;

    if (units == NULL) {
        return NULL;
    }

    for (i = 0; units[i].name != NULL; i++) {
        /* DBW is not the name of dBm */
        if ((units[i].unit == unit) && (units[i].mult == 1) && (units[i].multipliers != SCPI_UNIT_MULTIPLIERS_DB_POWER)) {
            return units[i].name;
        }
    }

    return NULL;
}

/**
 * Transform number to base units
 * @param context
 * @param unit text representation of unit
 * @param len length of text representation
 * @param value preparsed numeric value
 * @return TRUE if value parameter was converted to base units
 */
static scpi_bool_t transformNumber(scpi_t * context, const char * unit, size_t len, scpi_number_t * value) {
    size_t s;
    const scpi_unit_def_t * unitDef;
    const unit_multiplier_t * multiplier = &no_multiplier;
    s = skipWhitespace(unit, len);

    if (s == len) {
        value->unit = SCPI_UNIT_NONE;
        return TRUE;
    }

    /* IEEE 488.2 7.7.3.4 */
    if (len - s > 12) {
        SCPI_ErrorPush(context, SCPI_ERROR_SUFFIX_TOO_LONG);
        return FALSE;
    }

    unitDef = translateUnit(context->units, unit + s, len - s);

    if (unitDef == NULL) {
        unitDef = translateMultipliedUnit(context->units, unit + s, len - s, &multiplier);
    }

    if ((unitDef == NULL) || (unitDef->mult == 0)) {
        SCPI_ErrorPush(context, SCPI_ERROR_INVALID_SUFFIX);
        return FALSE;
    }

    switch (unitDef->multipliers) {
        case SCPI_UNIT_MULTIPLIERS_DB_AMPLITUDE:
            value->content.value += 20 * multiplier->exponent;
            break;
        case SCPI_UNIT_MULTIPLIERS_DB_POWER:
            /* 1 W is 30 dBm */
            value->content.value += 10 * multiplier->exponent + 30;
            break;
        case SCPI_UNIT_MULTIPLIERS_MEGA:
            /* IEEE 488.2 tab 7-1: MOHM and MHZ are mega */
            value->content.value *= unitDef->mult * ((multiplier->exponent == -3) ? 1e6 : multiplier->mult);
            break;
        default:
            value->content.value *= unitDef->mult * multiplier->mult;
            break;
    }
    value->unit = unitDef->unit;

    return TRUE;
}

static scpi_bool_t isDigitChar(char c) {
    return ((c >= '0') && (c <= '9')) ? TRUE : FALSE;
}

/**
 * Find the suffix of decimal numeric program data with suffix
 * (IEEE 488.2 7.7.2.2, 7.7.3.2), already accepted by the scanner
 * @param param the program data
 * @param token the suffix
 */
static void suffixProgramData(const scpi_parameter_t * param, scpi_token_t * token) {
    char * p = param->ptr;
    char * end = param->ptr + param->len;
    char * e;

    if ((p < end) && ((*p == '+') || (*p == '-'))) {
        p++;
    }
    while ((p < end) && (isDigitChar(*p) || (*p == '.'))) {
        p++;
    }
    /* an exponent may follow white space, otherwise E starts the suffix */
    for (e = p; (e < end) && isWhiteSpace(*e); e++) {
    }
    if ((e < end) && ((*e == 'E') || (*e == 'e'))) {
        for (e++; (e < end) && isWhiteSpace(*e); e++) {
        }
        if ((e < end) && ((*e == '+') || (*e == '-'))) {
            e++;
        }
        if ((e < end) && isDigitChar(*e)) {
            for (p = e; (p < end) && isDigitChar(*p); p++) {
            }
        }
    }
    while ((p < end) && isWhiteSpace(*p)) {
        p++;
    }
    token->type = SCPI_TOKEN_SUFFIX_PROGRAM_DATA;
    token->ptr = p;
    token->len = (int) (end - p);
}

/**
 * Parse parameter as number, number with unit or special value (min, max, default, ...)
 * @param context
 * @param value return value, unchanged if FALSE is returned
 * @param mandatory if the parameter is mandatory
 * @return
 */
scpi_bool_t SCPI_ParamNumber(scpi_t * context, const scpi_choice_def_t * special, scpi_number_t * value, scpi_bool_t mandatory) {
    scpi_token_t token;
    scpi_parameter_t param;
    scpi_bool_t result;
    int32_t tag;
    scpi_number_t number;

    if (!value) {
        SCPI_ErrorPush(context, SCPI_ERROR_SYSTEM_ERROR);
        return FALSE;
    }

    result = SCPI_Parameter(context, &param, mandatory);

    if (!result) {
        return result;
    }

    switch (param.type) {
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
        case SCPI_TOKEN_PROGRAM_MNEMONIC:
            number.unit = SCPI_UNIT_NONE;
            number.special = FALSE;
            result = TRUE;
            break;
        default:
            break;
    }

    switch (param.type) {
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
        case SCPI_TOKEN_PROGRAM_MNEMONIC:
            number.base = 10;
            break;
        case SCPI_TOKEN_BINNUM:
            number.base = 2;
            break;
        case SCPI_TOKEN_HEXNUM:
            number.base = 16;
            break;
        case SCPI_TOKEN_OCTNUM:
            number.base = 8;
            break;
        default:
            break;
    }

    switch (param.type) {
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA:
        case SCPI_TOKEN_HEXNUM:
        case SCPI_TOKEN_OCTNUM:
        case SCPI_TOKEN_BINNUM:
            result = SCPI_ParamToDouble(context, &param, &(number.content.value));
            break;
        case SCPI_TOKEN_DECIMAL_NUMERIC_PROGRAM_DATA_WITH_SUFFIX:
            suffixProgramData(&param, &token);

            result = SCPI_ParamToDouble(context, &param, &(number.content.value))
                    && transformNumber(context, token.ptr, token.len, &number);
            /* SCPI-99 7.2 */
            if (result && (number.content.value > SCPI_STD_INFINITY || number.content.value < -SCPI_STD_INFINITY)) {
                SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
                result = FALSE;
            }
            break;
        case SCPI_TOKEN_PROGRAM_MNEMONIC:
            /* convert string to special number type */
            result = SCPI_ParamToChoice(context, &param, special, &tag);
            if (result) {
                number.special = TRUE;
                number.content.tag = tag;
            }

            break;
        default:
            SCPI_ErrorPush(context, SCPI_ERROR_DATA_TYPE_ERROR);
            result = FALSE;
    }

    if (result) {
        *value = number;
    }

    return result;
}

/**
 * Convert scpi_number_t to string
 * @param context
 * @param value number value
 * @param str target string
 * @param len max length of string including null-character termination
 * @return number of chars written to string
 */
size_t SCPI_NumberToStr(scpi_t * context, const scpi_choice_def_t * special, scpi_number_t * value, char * str, size_t len) {
    const char * type;
    const char * unit;
    size_t result;

    if (!value || !str || len==0) {
        return 0;
    }

    if (value->special) {
        switch (value->content.tag) {
            case SCPI_NUM_INF:
                return SCPI_DoubleToStr(INFINITY, str, len);
            case SCPI_NUM_NINF:
                return SCPI_DoubleToStr(-INFINITY, str, len);
            case SCPI_NUM_NAN:
                return SCPI_DoubleToStr(NAN, str, len);
            default:
                break;
        }
        if (SCPI_ChoiceToName(special, value->content.tag, &type)) {
            strncpy(str, type, len);
            result = SCPIDEFINE_strnlen(str, len - 1);
            str[result] = '\0';
            return result;
        } else {
            str[0] = '\0';
            return 0;
        }
    }

    result = SCPI_DoubleToStr(value->content.value, str, len);

    if (result + 1 < len) {
        unit = translateUnitInverse(context->units, value->unit);

        if (unit) {
            strncat(str, " ", len - result);
            if (result + 2 < len) {
                strncat(str, unit, len - result - 2);
            }
            result = strlen(str);
        }
    }

    return result;
}
