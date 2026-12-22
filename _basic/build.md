---
title: Build and installation
order: 7
---

The library is written in C89/C99, can be compiled also by a C++ compiler and has no dependencies except the standard C library.

Linux and other UNIX systems
---

```sh
make            # build static and shared library and examples
make test       # run unit tests, requires CUnit
make install    # install to /usr/local, DESTDIR and PREFIX can be changed
```

The library is created in `libscpi/dist/`. Pass [configuration]({{ site.baseurl }}/basic/config) options in `CFLAGS`, e.g. `CFLAGS=-DUSE_COMMAND_SUBTABLES=1 make`, and compile your application with the same options.

```sh
cc app.c -lscpi -lm
```

The VXI-11 example is built separately by `make -C examples vxi11`. It needs `rpcgen` and `libtirpc`.

Embedded systems
---

Add all files from `libscpi/src/` to your project and `libscpi/inc/` to the include path.

* **Zephyr** - the repository is a Zephyr module, see `zephyr/module.yml`
* **PlatformIO** - the repository contains `library.json`, so it can be used in `lib_deps`

Fuzzing
---

```sh
make -C libscpi fuzz-run FUZZTIME=600
```

It requires clang with libFuzzer. New inputs and crashes are written to `libscpi/fuzz/work/`.
