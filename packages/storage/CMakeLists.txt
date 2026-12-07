# stubn::storage — small files on the SD card (stdio; FAT on the DS once
# fatInitDefault() has mounted it), used for settings and save games.
add_library(stubn_storage STATIC src/file.cpp)
add_library(stubn::storage ALIAS stubn_storage)
target_include_directories(stubn_storage PUBLIC include)
target_link_libraries(stubn_storage PUBLIC stubn::options)
