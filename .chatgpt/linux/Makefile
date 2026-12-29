CC ?= cc
CFLAGS ?= -O2 -g0
WARN = -Wall -Wextra -Wformat=2 -Werror
LIB = libdst_hypercore.so
EXE = dontstarve_dedicated_server_nullrenderer_x64
TESTBIN = testes/build/$(EXE)
export TMPDIR := $(CURDIR)
.PHONY: all test
all: $(LIB)

$(LIB): src/hypercore.c
	$(CC) -std=gnu11 $(CFLAGS) $(WARN) -fPIC -shared -Wl,-z,relro,-z,now,-z,defs -o "$@" "$<" -ldl -pthread

$(TESTBIN): testes/sonda.c
	mkdir -p testes/build
	$(CC) -std=gnu11 $(CFLAGS) $(WARN) -o "$@" "$<" -pthread

test: all $(TESTBIN)
	bash testes/testar.sh
