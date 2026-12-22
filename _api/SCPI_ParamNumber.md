---
title: SCPI_ParamNumber()
category: parameters
order: 90
---

```c
scpi_bool_t
SCPI_ParamNumber(
    scpi_t * context,
    const scpi_choice_def_t * special,
    scpi_number_t * value,
    scpi_bool_t mandatory);
```

Read number with optional unit, or a special value like `MINimum`. The most universal function for numeric parameters.

`special` is the list of accepted special values, usually `scpi_special_numbers_def`. An own list can be used for each parameter.

The unit is searched in the list passed to [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init) and the value is converted to the base unit, e.g. `1.5 KV` is 1500 and `SCPI_UNIT_VOLT`. The callback must check that the unit is the expected one. See [Units and special numbers]({{ site.baseurl }}/basic/units).

Errors: -104 "Data type error", -131 "Invalid suffix", -134 "Suffix too long", -222 "Data out of range", -224 "Illegal parameter value" for an unknown special value. `value` is changed only on success.

If the parameter is missing, the result is `FALSE`. With `mandatory` set to `TRUE`, error -109 "Missing parameter" is also reported. Use [`SCPI_ParamErrorOccurred()`]({{ site.baseurl }}/api/SCPI_ParamErrorOccurred) to distinguish a missing optional parameter from an error.

Fields of `scpi_number_t`
---

* `special` - `TRUE` for a special value, `FALSE` for a number
* `content.tag` - tag of the special value, e.g. `SCPI_NUM_MIN`, valid only if `special` is `TRUE`
* `content.value` - value in base units, valid only if `special` is `FALSE`
* `unit` - unit of the value, `SCPI_UNIT_NONE` if there was no unit
* `base` - base in which the number was written: 10, 16, 8 or 2

Usage example
---

```c
/* accepts 0.25, 25 PCT, 250000 PPM, UP and DOWN */
static scpi_result_t DISP_Brightness(scpi_t * context) {
    scpi_number_t number;

    if (!SCPI_ParamNumber(context, scpi_special_numbers_def, &number, TRUE)) {
        return SCPI_RES_ERR;
    }

    if (number.special) {
        switch (number.content.tag) {
            case SCPI_NUM_UP: brightnessInc(); break;
            case SCPI_NUM_DOWN: brightnessDec(); break;
            default:
                SCPI_ErrorPush(context, SCPI_ERROR_ILLEGAL_PARAMETER_VALUE);
                return SCPI_RES_ERR;
        }
        return SCPI_RES_OK;
    }

    if (number.unit != SCPI_UNIT_NONE && number.unit != SCPI_UNIT_UNITLESS) {
        SCPI_ErrorPush(context, SCPI_ERROR_INVALID_SUFFIX);
        return SCPI_RES_ERR;
    }
    if (number.content.value < 0.0 || number.content.value > 1.0) {
        SCPI_ErrorPush(context, SCPI_ERROR_DATA_OUT_OF_RANGE);
        return SCPI_RES_ERR;
    }
    brightnessSet(number.content.value);
    return SCPI_RES_OK;
}
```
