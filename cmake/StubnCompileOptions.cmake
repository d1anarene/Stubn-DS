# Compile options shared by every Stubn target.
#
# Exceptions and RTTI are disabled on *both* targets so that code which
# compiles in native tests is guaranteed to compile for the DS as well.

add_library(stubn_options INTERFACE)
add_library(stubn::options ALIAS stubn_options)

target_compile_features(stubn_options INTERFACE cxx_std_20)
target_compile_options(stubn_options INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>
)

option(STUBN_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
if(STUBN_WARNINGS_AS_ERRORS)
    target_compile_options(stubn_options INTERFACE -Werror)
endif()

if(NOT NINTENDO_DS)
    option(STUBN_SANITIZERS "Build host targets with AddressSanitizer and UBSan" OFF)
    if(STUBN_SANITIZERS)
        target_compile_options(stubn_options INTERFACE
            -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        target_link_options(stubn_options INTERFACE -fsanitize=address,undefined)
    endif()
endif()
