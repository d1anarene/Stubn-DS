# stubn::audio — music and sound-effect requests, settings and UI cues.
# Platform independent; the DS app installs a Maxmod backend.
add_library(stubn_audio STATIC src/audio.cpp)
add_library(stubn::audio ALIAS stubn_audio)
target_include_directories(stubn_audio PUBLIC include)
target_link_libraries(stubn_audio PUBLIC stubn::options)
