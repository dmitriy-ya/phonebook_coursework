cmake_minimum_required(VERSION 3.12)
project(phonebook LANGUAGES CXX)

add_library(phonebook_core
    src/core/ContactValidator.cpp
    src/core/PhoneBook.cpp
)
target_compile_features(phonebook_core PUBLIC cxx_std_17)
target_include_directories(phonebook_core PUBLIC src)

add_executable(phonebook
    src/main.cpp
    src/console/ConsoleUI.cpp
    src/storage/FileContactStorage.cpp
)
target_link_libraries(phonebook PRIVATE phonebook_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(phonebook_tests tests/phonebook_tests.cpp src/storage/FileContactStorage.cpp)
    target_link_libraries(phonebook_tests PRIVATE phonebook_core)
    foreach(suite validation contacts storage)
        add_test(NAME ${suite} COMMAND phonebook_tests ${suite})
    endforeach()
    add_test(NAME console COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:phonebook> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/console.cmake)
endif()
