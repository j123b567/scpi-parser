---
title: Units and special numbers
order: 24
---

[`SCPI_ParamNumber()`]({{ site.baseurl }}/api/SCPI_ParamNumber) reads numbers with units and special values.

Special numbers
---

`scpi_special_numbers_def` contains

| Text | Tag |
|------|-----|
| `MINimum` | `SCPI_NUM_MIN` |
| `MAXimum` | `SCPI_NUM_MAX` |
| `DEFault` | `SCPI_NUM_DEF` |
| `UP` | `SCPI_NUM_UP` |
| `DOWN` | `SCPI_NUM_DOWN` |
| `NAN` | `SCPI_NUM_NAN` |
| `INFinity` | `SCPI_NUM_INF` |
| `NINFinity` | `SCPI_NUM_NINF` |
| `AUTO` | `SCPI_NUM_AUTO` |

You can define your own list for each parameter:

```c
static const scpi_choice_def_t range_special[] = {
    {"MINimum", SCPI_NUM_MIN},
    {"MAXimum", SCPI_NUM_MAX},
    SCPI_CHOICE_LIST_END
};
```

Units
---

`scpi_units_def` contains units from IEEE 488.2. Groups are enabled by [configuration]({{ site.baseurl }}/basic/config) options. Values are converted to the unit with multiplier 1, e.g. `10 MV` is 0.01 and `SCPI_UNIT_VOLT`.

| Option | Units |
|--------|-------|
| `USE_UNITS_PARTICLES` | `GY` - `SCPI_UNIT_GRAY`<br>`BQ` - `SCPI_UNIT_BECQUEREL`<br>`MOL` - `SCPI_UNIT_MOLE`<br>`NSV` `USV` `MSV` `SV` `KSV` `MASV` - `SCPI_UNIT_SIEVERT`<br>`EV` `KEV` `MAEV` `GEV` `TEV` - `SCPI_UNIT_ELECTRONVOLT`<br>`U` - `SCPI_UNIT_ATOMIC_MASS` |
| `USE_UNITS_ANGLE` | `DEG` `MNT` `SEC` - `SCPI_UNIT_DEGREE`<br>`GON` - `SCPI_UNIT_GRADE`<br>`RAD` - `SCPI_UNIT_RADIAN`<br>`REV` - `SCPI_UNIT_REVOLUTION`<br>`RS` - `SCPI_UNIT_STERADIAN` |
| `USE_UNITS_ELECTRIC` | `PF` `NF` `UF` `MF` `F` - `SCPI_UNIT_FARAD`<br>`UA` `MA` `A` `KA` - `SCPI_UNIT_AMPER`<br>`UV` `MV` `V` `KV` - `SCPI_UNIT_VOLT`<br>`OHM` `KOHM` `MOHM` - `SCPI_UNIT_OHM`<br>`UH` `MH` `H` - `SCPI_UNIT_HENRY` |
| `USE_UNITS_ELECTRIC_CHARGE_CONDUCTANCE` | `C` - `SCPI_UNIT_COULOMB`<br>`USIE` `MSIE` `SIE` - `SCPI_UNIT_SIEMENS` |
| `USE_UNITS_ENERGY_FORCE_MASS` | `J` `KJ` `MAJ` - `SCPI_UNIT_JOULE`<br>`N` `KN` - `SCPI_UNIT_NEWTON`<br>`ATM` - `SCPI_UNIT_ATMOSPHERE`<br>`INHG` - `SCPI_UNIT_INCH_OF_MERCURY`<br>`MMHG` - `SCPI_UNIT_MM_OF_MERCURY`<br>`TORR` - `SCPI_UNIT_TORT`<br>`BAR` - `SCPI_UNIT_BAR`<br>`PAL` `KPAL` `MAPAL` - `SCPI_UNIT_PASCAL`<br>`ST` - `SCPI_UNIT_STROKES`<br>`P` - `SCPI_UNIT_POISE`<br>`L` - `SCPI_UNIT_LITER`<br>`MG` `G` `KG` `TNE` - `SCPI_UNIT_KILOGRAM` |
| `USE_UNITS_FREQUENCY` | `HZ` `KHZ` `MHZ` `GHZ` - `SCPI_UNIT_HERTZ` |
| `USE_UNITS_DISTANCE` | `ASU` - `SCPI_UNIT_ASTRONOMIC_UNIT`<br>`PRS` - `SCPI_UNIT_PARSEC`<br>`NM` `UM` `MM` `M` `KM` - `SCPI_UNIT_METER` |
| `USE_UNITS_IMPERIAL` | `IN` - `SCPI_UNIT_INCH`<br>`FT` - `SCPI_UNIT_FOOT`<br>`MI` - `SCPI_UNIT_MILE`<br>`NAMI` - `SCPI_UNIT_NAUTICAL_MILE`<br>`FAR` - `SCPI_UNIT_FAHRENHEIT` |
| `USE_UNITS_LIGHT` | `LX` - `SCPI_UNIT_LUX`<br>`LM` - `SCPI_UNIT_LUMEN`<br>`CD` - `SCPI_UNIT_CANDELA` |
| `USE_UNITS_MAGNETIC` | `WB` - `SCPI_UNIT_WEBER`<br>`NT` `UT` `MT` `T` - `SCPI_UNIT_TESLA` |
| `USE_UNITS_POWER` | `W` - `SCPI_UNIT_WATT`<br>`DBM` `DBMW` - `SCPI_UNIT_DBM` |
| `USE_UNITS_RATIO` | `DB` - `SCPI_UNIT_DECIBEL`<br>`PCT` `PPM` - `SCPI_UNIT_UNITLESS` |
| `USE_UNITS_TEMPERATURE` | `CEL` - `SCPI_UNIT_CELSIUS`<br>`K` - `SCPI_UNIT_KELVIN` |
| `USE_UNITS_TIME` | `PS` `NS` `US` `MS` `S` `MIN` `HR` - `SCPI_UNIT_SECOND`<br>`D` - `SCPI_UNIT_DAY`<br>`ANN` - `SCPI_UNIT_YEAR` |

Only listed combinations of a multiplier and a unit are accepted. `M` means milli and `MA` means mega, except `MOHM` and `MHZ`, which mean mega. `MA` alone is milliampere.

You can pass your own list to [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init):

```c
static const scpi_unit_def_t my_units[] = {
    {"MV", SCPI_UNIT_VOLT, 1e-3},
    {"V", SCPI_UNIT_VOLT, 1},
    SCPI_UNITS_LIST_END
};
```
