# Live programs. Network code lives here (not in include/) so Boost.Beast is compiled only by these targets.
add_executable(live_book live_book.cpp)
target_link_libraries(live_book PRIVATE feed_handler Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)

# GCC reports -Wnull-dereference inside Boost.Asio after inlining, so system headers don't hide it.
# Source-file options come after target options on the command line, so this wins over fh_warnings.
set_source_files_properties(live_book.cpp PROPERTIES COMPILE_OPTIONS -Wno-null-dereference)
