add_executable(fh_bench
    smoke_bench.cpp
    bookside_bench.cpp
    bookside_latency_bench.cpp
    bytes_to_book_latency_bench.cpp
    publish_latency_bench.cpp)
target_link_libraries(fh_bench PRIVATE feed_handler benchmark::benchmark_main)

add_executable(clock_probe clock_probe.cpp)

add_executable(differential_testing_ladder_vs_map differential_testing_ladder_vs_map.cpp)
target_link_libraries(differential_testing_ladder_vs_map PRIVATE feed_handler)
