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
