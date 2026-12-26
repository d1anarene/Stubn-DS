add_library(stubn_net INTERFACE)
add_library(stubn::net ALIAS stubn_net)
target_include_directories(stubn_net INTERFACE include)
