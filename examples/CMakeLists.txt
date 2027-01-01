cmake_minimum_required(VERSION 3.21)
project(QuirewiseIcnsConsumer C)

# Minimal downstream project: consumes only the installed public package.
find_package(QuirewiseIcns 0.10 CONFIG REQUIRED)

add_executable(qwicns_consumer consumer.c)
target_compile_features(qwicns_consumer PRIVATE c_std_11)
target_link_libraries(qwicns_consumer PRIVATE Quirewise::Icns)
