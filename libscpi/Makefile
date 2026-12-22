VERSION = 3.0.0
SOVERSION = $(firstword $(subst ., ,$(VERSION)))
LIBNAME = scpi

CFLAGS += -Wextra -Wmissing-prototypes -Wimplicit -Iinc
CFLAGS_SHARED += $(CFLAGS) -fPIC
LDFLAGS += -lm -Wl,--as-needed
#TESTCFLAGS += $(CFLAGS) `pkg-config --cflags cunit`
#TESTLDFLAGS += $(LDFLAGS) `pkg-config --libs cunit`
TESTCFLAGS += $(CFLAGS)
TESTLDFLAGS += $(LDFLAGS) -lcunit

OBJDIR=obj
OBJDIR_STATIC=$(OBJDIR)/static
OBJDIR_SHARED=$(OBJDIR)/shared
DISTDIR=dist
TESTDIR=test

PREFIX := $(DESTDIR)/usr/local
LIBDIR := $(PREFIX)/lib
INCDIR := $(PREFIX)/include

STATICLIBFLAGS = rcs
SHAREDLIBFLAGS = $(LDFLAGS) -shared -Wl,-soname,$(SHAREDLIBSONAME)

STATICLIB = lib$(LIBNAME).a
SHAREDLIB = lib$(LIBNAME).so
SHAREDLIBSONAME = $(SHAREDLIB).$(SOVERSION)
SHAREDLIBVER = $(SHAREDLIB).$(VERSION)

SRCS = $(addprefix src/, \
	error.c fifo.c ieee488.c \
	minimal.c parser.c units.c utils.c \
	scanner.c expression.c help.c \
	)

OBJS_STATIC = $(addprefix $(OBJDIR_STATIC)/, $(notdir $(SRCS:.c=.o)))
OBJS_SHARED = $(addprefix $(OBJDIR_SHARED)/, $(notdir $(SRCS:.c=.o)))

HDRS = $(addprefix inc/scpi/, \
	scpi.h constants.h error.h \
	ieee488.h minimal.h parser.h types.h units.h \
	expression.h help.h \
	) \
	$(addprefix src/, \
	scanner_private.h utils_private.h fifo_private.h \
	parser_private.h \
	) \


TESTS = $(addprefix $(TESTDIR)/, \
	test_fifo.c test_scpi_utils.c test_program_data.c test_scanner.c test_parser.c test_help.c \
	)

TESTS_OBJS = $(TESTS:.c=.o)
TESTS_BINS = $(TESTS_OBJS:.o=.test)

FUZZCC ?= clang
FUZZCFLAGS ?= -g -O1 -fno-omit-frame-pointer -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined
FUZZDIR = fuzz
FUZZBIN = $(FUZZDIR)/fuzz_scpi
FUZZWORKDIR = $(FUZZDIR)/work
FUZZTIME ?= 60

.PHONY: all clean static shared test install fuzz fuzz-run

all: static shared

static: $(DISTDIR)/$(STATICLIB)

shared: $(DISTDIR)/$(SHAREDLIBVER)

clean:
	$(RM) -r $(OBJDIR) $(DISTDIR) $(TESTS_BINS) $(TESTS_OBJS) $(FUZZBIN)

test: $(TESTS_BINS)
	$(TESTS_BINS:.test=.test &&) true

fuzz: $(FUZZBIN)

fuzz-run: $(FUZZBIN)
	mkdir -p $(FUZZWORKDIR)
	$(FUZZBIN) -dict=$(FUZZDIR)/scpi.dict -max_len=512 -max_total_time=$(FUZZTIME) \
		-artifact_prefix=$(FUZZWORKDIR)/ $(FUZZWORKDIR) $(FUZZDIR)/corpus

$(FUZZBIN): $(FUZZDIR)/fuzz_scpi.c $(SRCS) $(HDRS)
	$(FUZZCC) $(FUZZCFLAGS) $(CPPFLAGS) -Iinc -o $@ $(FUZZDIR)/fuzz_scpi.c $(SRCS) -lm

install: $(DISTDIR)/$(STATICLIB) $(DISTDIR)/$(SHAREDLIBVER)
	test -d $(PREFIX) || mkdir $(PREFIX)
	test -d $(LIBDIR) || mkdir $(LIBDIR)
	test -d $(INCDIR) || mkdir $(INCDIR)
	test -d $(INCDIR)/scpi || mkdir $(INCDIR)/scpi
	install -m 0644 $(DISTDIR)/$(STATICLIB) $(LIBDIR)
	install -m 0644 $(DISTDIR)/$(SHAREDLIBVER) $(LIBDIR)
	ln -sf $(SHAREDLIBVER) $(LIBDIR)/$(SHAREDLIBSONAME)
	ln -sf $(SHAREDLIBSONAME) $(LIBDIR)/$(SHAREDLIB)
	install -m 0644 inc/scpi/*.h $(INCDIR)/scpi

$(OBJDIR_STATIC):
	mkdir -p $@

$(OBJDIR_SHARED):
	mkdir -p $@

$(DISTDIR):
	mkdir -p $@

$(OBJDIR_STATIC)/%.o: src/%.c $(HDRS) | $(OBJDIR_STATIC)
	$(CC) -c $(CFLAGS) $(CPPFLAGS) -o $@ $<

$(OBJDIR_SHARED)/%.o: src/%.c $(HDRS) | $(OBJDIR_SHARED)
	$(CC) -c $(CFLAGS_SHARED) $(CPPFLAGS) -o $@ $<

$(DISTDIR)/$(STATICLIB): $(OBJS_STATIC) | $(DISTDIR)
	$(AR) $(STATICLIBFLAGS) $(DISTDIR)/$(STATICLIB) $(OBJS_STATIC)

$(DISTDIR)/$(SHAREDLIBVER): $(OBJS_SHARED) | $(DISTDIR)
	$(CC) $(SHAREDLIBFLAGS) -o $(DISTDIR)/$(SHAREDLIBVER) $(OBJS_SHARED) -lm

$(TESTDIR)/%.o: $(TESTDIR)/%.c
	$(CC) -c $(TESTCFLAGS) $(CPPFLAGS) -o $@ $<

$(TESTDIR)/%.test: $(TESTDIR)/%.o $(DISTDIR)/$(STATICLIB)
	$(CC) $< -o $@ $(DISTDIR)/$(STATICLIB) $(TESTLDFLAGS)



