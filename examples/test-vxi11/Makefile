
PROG = test

GENERATED = vxi11.h vxi11_xdr.c vxi11_svc.c
SRCS = main.c vxi11_xdr.c vxi11_svc.c ../common/scpi-def.c
CFLAGS += -Wextra -Wmissing-prototypes -Wimplicit -I ../../libscpi/inc/ -I /usr/include/tirpc
LDFLAGS += ../../libscpi/dist/libscpi.a -lm -ltirpc -Wl,--as-needed
RPCGEN ?= rpcgen

.PHONY: clean all

all: $(PROG)

OBJS = $(SRCS:.c=.o)

.c.o:
	$(CC) -c $(CFLAGS) $(CPPFLAGS) -o $@ $<

$(PROG): $(OBJS)
	$(CC) -o $@ $(OBJS) $(CFLAGS) $(LDFLAGS)

$(OBJS): vxi11.h

vxi11.h: vxi11.x
	$(RM) $@
	$(RPCGEN) -M -h -o $@ vxi11.x

vxi11_xdr.c: vxi11.x
	$(RM) $@
	$(RPCGEN) -M -c -o $@ vxi11.x

vxi11_svc.c: vxi11.x
	$(RM) $@
	$(RPCGEN) -M -m -o $@ vxi11.x

clean:
	$(RM) $(PROG) $(OBJS) $(GENERATED)
