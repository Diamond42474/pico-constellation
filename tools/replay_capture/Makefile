CC ?= cc
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra
CPPFLAGS += -I$(ROOT)/lib/peregrine-constellation/Core/Inc \
            -I$(ROOT)/lib/peregrine-constellation/lib/c-logger/c-logger

ROOT := $(abspath ../..)
PEPERIGINE ?= $(ROOT)/lib/peregrine-constellation
CLOGGER := $(PEPERIGINE)/lib/c-logger/c-logger

CRT_SOURCES := \
    replay.c \
    host_stubs.c \
    $(PEPERIGINE)/Core/Src/decoding/fsk_decoder.c \
    $(PEPERIGINE)/Core/Src/decoding/decoder.c \
    $(PEPERIGINE)/Core/Src/decoding/packet_decoder.c \
    $(PEPERIGINE)/Core/Src/decoding/byte_assembler.c \
    $(PEPERIGINE)/Core/Src/packet.c \
    $(PEPERIGINE)/Core/Src/dsp/filters.c \
    $(PEPERIGINE)/Core/Src/utils/goertzel.c \
    $(PEPERIGINE)/Core/Src/utils/time_utils.c \
    $(PEPERIGINE)/Core/Src/utils/circular_buffer.c \
    $(CLOGGER)/c-logger.c

.PHONY: all clean

all: replay_capture

replay_capture: $(CRT_SOURCES) | $(PEPERIGINE)/Core/Inc/interface/pconfig.h
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CRT_SOURCES) -lm -o $@

clean:
	rm -f replay_capture