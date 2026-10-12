add_executable(test_data_structures_heaps test_heaps.cpp)
target_link_libraries(test_data_structures_heaps PRIVATE
    data_structures::binary_heap data_structures::pairing_heap
    data_structures::fibonacci_heap GTest::gtest_main)
add_test(NAME data_structures.heaps COMMAND test_data_structures_heaps)
