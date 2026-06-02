cmake_minimum_required(VERSION 3.17)

set(SOLUTION_NAME SREES_2026_Osmanbasic_PFPolar)

project(${SOLUTION_NAME})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCE_ROOT ${CMAKE_CURRENT_LIST_DIR})

if (WIN32)
    set(HOME_ROOT $ENV{USERPROFILE})
    string(REPLACE "\\" "/" HOME_ROOT "${HOME_ROOT}")
else()
    set(HOME_ROOT $ENV{HOME})
endif()

set(NATID_SDK_ROOT ${HOME_ROOT}/natID.SDK)

include(${NATID_SDK_ROOT}/DevEnv/Common.cmake)
include(${NATID_SDK_ROOT}/DevEnv/MatrixLib.cmake)

add_executable(${SOLUTION_NAME}
    main.cpp
    DataReader.cpp
    YBusBuilder.cpp
    PowerFlowSolver.cpp
)

target_link_libraries(${SOLUTION_NAME}
    debug ${MU_LIB_DEBUG} optimized ${MU_LIB_RELEASE}
    debug ${MATRIX_LIB_DEBUG} optimized ${MATRIX_LIB_RELEASE}
)

setIDEPropertiesForExecutable(${SOLUTION_NAME})

add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/data
)
add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${NATID_SDK_ROOT}/bin/Matrix.dll
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/Matrix.dll
)
add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${NATID_SDK_ROOT}/bin/mainUtils.dll
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/mainUtils.dll
)