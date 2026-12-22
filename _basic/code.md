---
title: Source code organisation
order: 5
---

* `libscpi/inc/scpi/` - public headers
  * `scpi.h` - main include file, only this one should be included
  * `config.h` - default [configuration]({{ site.baseurl }}/basic/config)
* `libscpi/src/` - library source codes
  * `parser.c` - input processing, reading parameters and writing results
  * `scanner.c` - incremental scanner of program messages
  * `expression.c` - numeric lists and channel lists
  * `units.c` - units and special numbers (`DEF`, `MIN`, `MAX`, ...)
  * `error.c`, `fifo.c` - error queue
  * `ieee488.c` - IEEE 488.2 mandatory commands and status registers
  * `minimal.c` - SCPI mandatory commands
  * `utils.c` - conversions, string handling and matching of command patterns
* `libscpi/test/` - unit tests using CUnit
* `libscpi/fuzz/` - libFuzzer harness
* `doc/scpi.abnf` - grammar of the accepted input and generated output
* `zephyr/` - Zephyr module
* `library.json` - PlatformIO library definition
* `examples/`
  * `common/scpi-def.c` - common implementation of an instrument
  * `common-cxx/scpi-def.cpp` - the same in C++
  * `test-parser/` - non-interactive demo
  * `test-interactive/`, `test-interactive-cxx/` - command line interactive demo
  * `test-tcp/` - TCP server (port 5025)
  * `test-tcp-srq/` - TCP server with control connection and SRQ
  * `test-vxi11/` - VXI-11 server
  * `test-LwIP-netconn/` - server using LwIP netconn API
  * `test-CVI_w_GUI/` - LabWindows/CVI example, its project file is outdated

Examples are for educational purposes and are not production ready.
