CC:=gcc
IDIR:=-I./include/ -I./src/
CFLAGS:=-Wall -Wextra -Werror -lm -lpthread -mcx16 $(IDIR)

SRCS:= $(wildcard src/*.c) 
DEPS:= $(wildcard src/*.h)

LIBSLIDE:= bin/libslide.a

DEBUG_FLAGS:= -g -O0 -DDEBUG=1  #-fsanitize=thread
RELEASE_FLAGS:= -O2 -DRELEASE=1 

BUILD ?= debug

ifeq ($(BUILD),release)
    CFLAGS += $(RELEASE_FLAGS)
	OBJS:= $(SRCS:src/%.c=build/obj/release/%.o)
	TMP_DIR:= ./build/obj/release
else
    CFLAGS += $(DEBUG_FLAGS)
	OBJS:= $(SRCS:src/%.c=build/obj/debug/%.o)
	TMP_DIR:= ./build/obj/debug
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
	ar rcs $(LIBSLIDE) $(OBJS) $(TMP_DIR)/lstack.o

app:
	$(CC) $(CFLAGS) bench/stress_std.c bench/stress_common.c -o bin/glibc_bench
	$(CC) $(CFLAGS) -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free -ljemalloc  bench/stress_std.c bench/stress_common.c -o bin/jemalloc_bench
	$(CC) $(CFLAGS) -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free -ltcmalloc  bench/stress_std.c bench/stress_common.c -o bin/tcmalloc_bench
	$(CC) $(CFLAGS) -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free -lmimalloc  bench/stress_std.c bench/stress_common.c -o bin/mimalloc_bench
	$(CC) $(CFLAGS) bench/stress_custom.c bench/stress_common.c $(LIBSLIDE) -o bin/salloc_bench
	$(CC) $(CFLAGS) bench/main.c $(LIBSLIDE) -o bin/main
	

clean:
	rm -rf $(TMP_DIR) bin
	mkdir $(TMP_DIR) bin
	$(CC) $(CFLAGS) -c lstack/lstack.c -o $(TMP_DIR)/lstack.o
