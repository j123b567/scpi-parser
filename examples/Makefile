.PHONY: clean all cli tcp vxi11

all: cli tcp

cli:
	$(MAKE) -C test-interactive
	$(MAKE) -C test-interactive-cxx
	$(MAKE) -C test-parser

tcp:
	$(MAKE) -C test-tcp
	$(MAKE) -C test-tcp-srq

vxi11:
	$(MAKE) -C test-vxi11

clean:
	$(MAKE) clean -C test-interactive
	$(MAKE) clean -C test-interactive-cxx
	$(MAKE) clean -C test-parser
	$(MAKE) clean -C test-tcp
	$(MAKE) clean -C test-tcp-srq
	$(MAKE) clean -C test-vxi11


