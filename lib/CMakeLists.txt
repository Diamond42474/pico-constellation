# Add the peregrine-constellation library
add_subdirectory(peregrine-constellation/Core)

# Add C-Logger library
set(C_LOGGER_ENABLE_TESTS OFF)
add_subdirectory(c-logger)