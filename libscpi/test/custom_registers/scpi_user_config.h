/*
 * Configuration for running the tests with device-dependent status registers:
 * CFLAGS="-DSCPI_USER_CONFIG -Itest/custom_registers" make -C libscpi clean test
 */

#ifndef SCPI_USER_CONFIG_H
#define SCPI_USER_CONFIG_H

#define USE_CUSTOM_REGISTERS 1

#define USER_REGISTERS \
    SCPI_REG_DEV, \
    SCPI_REG_DEVE, \
    SCPI_REG_DEVC, \
    SCPI_REG_DEVPTR, \
    SCPI_REG_DEVNTR,

#define USER_REGISTER_GROUPS \
    SCPI_REG_GROUP_DEV,

#define USER_REGISTER_DETAILS \
    { SCPI_REG_CLASS_EVEN, SCPI_REG_GROUP_DEV }, \
    { SCPI_REG_CLASS_ENAB, SCPI_REG_GROUP_DEV }, \
    { SCPI_REG_CLASS_COND, SCPI_REG_GROUP_DEV }, \
    { SCPI_REG_CLASS_PTR, SCPI_REG_GROUP_DEV }, \
    { SCPI_REG_CLASS_NTR, SCPI_REG_GROUP_DEV },

/* reports to QUEStionable condition bit 9 */
#define USER_REGISTER_GROUP_DETAILS \
    { SCPI_REG_DEV, SCPI_REG_DEVE, SCPI_REG_DEVC, SCPI_REG_DEVPTR, SCPI_REG_DEVNTR, SCPI_REG_QUESC, 0x0200 },

#endif
