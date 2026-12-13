add_executable(fh_bench
    smoke_bench.cpp
    bookside_bench.cpp)
target_link_libraries(fh_bench PRIVATE feed_handler benchmark::benchmark_main)
