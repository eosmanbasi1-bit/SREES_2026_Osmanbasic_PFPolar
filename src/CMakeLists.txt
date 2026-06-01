cmake_minimum_required(VERSION 3.15)

project(SREES_2026_Osmanbasic_PFPolar)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SREES_2026_Osmanbasic_PFPolar
    main.cpp
    DataReader.cpp
    YBusBuilder.cpp
)

add_custom_command(TARGET SREES_2026_Osmanbasic_PFPolar POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:SREES_2026_Osmanbasic_PFPolar>/data
)