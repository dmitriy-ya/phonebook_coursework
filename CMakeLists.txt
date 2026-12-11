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

option(BUILD_PHONEBOOK_GUI "Build the Qt Widgets phone book" OFF)
if(BUILD_PHONEBOOK_GUI)
    find_package(Qt5 5.14.2 EXACT REQUIRED COMPONENTS Widgets Sql)
    add_library(phonebook_widgets src/gui/MainWindow.cpp src/gui/ContactDialog.cpp)
    target_link_libraries(phonebook_widgets PUBLIC phonebook_core Qt5::Widgets)

    add_library(phonebook_postgres src/storage/PostgresContactStorage.cpp)
    target_link_libraries(phonebook_postgres PUBLIC phonebook_core Qt5::Sql)

    add_executable(phonebook_gui src/gui/main.cpp src/storage/FileContactStorage.cpp)
    target_link_libraries(phonebook_gui PRIVATE phonebook_widgets phonebook_postgres)

    if(BUILD_TESTING)
        add_executable(gui_tests tests/gui_tests.cpp src/storage/FileContactStorage.cpp)
        target_link_libraries(gui_tests PRIVATE phonebook_widgets)
        add_test(NAME gui COMMAND gui_tests -platform offscreen)
        set_tests_properties(gui PROPERTIES TIMEOUT 20)

        add_executable(postgres_tests tests/postgres_tests.cpp)
        target_link_libraries(postgres_tests PRIVATE phonebook_postgres)
        add_test(NAME postgres COMMAND postgres_tests)
        set_tests_properties(postgres PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)
    endif()
endif()
