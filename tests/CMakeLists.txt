add_executable(fh_tests
    toolchain_test.cpp
    orderbook/l2/bookside_vector_test.cpp
    orderbook/l2/bookside_map_test.cpp
    orderbook/l2/bookside_ladder_test.cpp
    orderbook/l2/orderbook_test.cpp
    orderbook/l2/book_sink_test.cpp
    binance/sbe_decoder_test.cpp
    binance/sbe_decoder_snapshot_test.cpp
    binance/sequence_rules_test.cpp
    binance/feed_handler_test.cpp
    binance/feed_loop_test.cpp
    concurrency/seqlock_test.cpp)
target_link_libraries(fh_tests PRIVATE feed_handler GTest::gtest_main)

# TSan aborts with "unexpected memory mapping" on kernels with high mmap ASLR
# entropy (e.g. the Docker Desktop VM). Run test binaries with ASLR disabled.
if(FH_SANITIZER STREQUAL "thread" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set_target_properties(fh_tests PROPERTIES
        CROSSCOMPILING_EMULATOR "setarch;${CMAKE_SYSTEM_PROCESSOR};-R")
endif()

include(GoogleTest)
gtest_discover_tests(fh_tests)
