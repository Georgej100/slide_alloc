CC:=gcc
IDIR:=-I./include/ -I./src/
CFLAGS:=-Wall -Wextra -Werror -lm -lpthread $(IDIR)

SRCS:= $(wildcard src/*.c)
DEPS:= $(wildcard src/*.h)

LIBSLIDE:= bin/libslide.a

DEBUG_FLAGS:= -g -O0 -DDEBUG=1
RELEASE_FLAGS:= -O2 -DRELEASE=1

BUILD ?= debug

ifeq ($(BUILD),release)
    CFLAGS += $(RELEASE_FLAGS)
	OBJS:= $(SRCS:src/%.c=build/obj/release/%.o)
	TMP_DIR:= ./build/obj/release bin
else
    CFLAGS += $(DEBUG_FLAGS)
	OBJS:= $(SRCS:src/%.c=build/obj/debug/%.o)
	TMP_DIR:= ./build/obj/debug bin
endif

SYSTEM ?= std

ifeq ($(SYSTEM),std)
    CFLAGS += -DUSE_STD_SYS
else
    CFLAGS += -DUSE_EMBEDDED_SYS
endif

.PHONY: all clean 

all: clean $(LIBSLIDE) app

build/obj/debug/%.o: src/%.c $(DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/obj/release/%.o: src/%.c $(DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(LIBSLIDE): $(OBJS)
	@mkdir -p $(dir @a)
	ar rcs $(LIBSLIDE) $(OBJS)

app:
	$(CC) $(CFLAGS) bench/stress_std.c bench/stress_common.c -o bin/glibc_bench
	$(CC) $(CFLAGS) -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free -ljemalloc  bench/stress_std.c bench/stress_common.c -o bin/jemalloc_bench
	$(CC) $(CFLAGS) -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free -ltcmalloc  bench/stress_std.c bench/stress_common.c -o bin/tcmalloc_bench
	$(CC) $(CFLAGS) -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free -lmimalloc  bench/stress_std.c bench/stress_common.c -o bin/mimalloc_bench
	

clean:
	rm -rf $(TMP_DIR)
	mkdir $(TMP_DIR)
