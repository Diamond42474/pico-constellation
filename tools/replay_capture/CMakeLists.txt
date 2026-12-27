cmake_minimum_required(VERSION 3.16)
project(replay_capture LANGUAGES C)

set(PEREGRINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../lib/peregrine-constellation"
    CACHE PATH "Path to the peregrine-constellation checkout/submodule")
set(CLOG_DIR "${PEREGRINE_DIR}/lib/c-logger/c-logger"
    CACHE PATH "Path to the c-logger source inside peregrine-constellation")

set(Replay_SOURCES
    replay.c
    host_stubs.c
    ${PEREGRINE_DIR}/Core/Src/decoding/fsk_decoder.c
    ${PEREGRINE_DIR}/Core/Src/decoding/decoder.c
    ${PEREGRINE_DIR}/Core/Src/decoding/packet_decoder.c
    ${PEREGRINE_DIR}/Core/Src/decoding/byte_assembler.c
    ${PEREGRINE_DIR}/Core/Src/packet.c
    ${PEREGRINE_DIR}/Core/Src/crc16.c
    ${PEREGRINE_DIR}/Core/Src/dsp/filters.c
    ${PEREGRINE_DIR}/Core/Src/utils/goertzel.c
    ${PEREGRINE_DIR}/Core/Src/utils/time_utils.c
    ${PEREGRINE_DIR}/Core/Src/utils/circular_buffer.c
    ${CLOG_DIR}/c-logger.c
)

add_executable(replay_capture ${Replay_SOURCES})
target_include_directories(replay_capture PRIVATE
    ${PEREGRINE_DIR}/Core/Inc
    ${CLOG_DIR}
)
target_compile_features(replay_capture PRIVATE c_std_11)
target_link_libraries(replay_capture PRIVATE m)