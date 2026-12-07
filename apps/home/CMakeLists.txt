# Stubn Home — switch lights and read sensors over Wi-Fi (Home Assistant,
# Shelly). The platform-independent core comes first; the DS app follows.

add_library(home_core STATIC
    src/client.cpp
    src/config.cpp
    src/house.cpp
    src/http.cpp
    src/json.cpp
    src/sha256.cpp
)
target_include_directories(home_core PUBLIC src)
target_link_libraries(home_core PUBLIC stubn::options)
