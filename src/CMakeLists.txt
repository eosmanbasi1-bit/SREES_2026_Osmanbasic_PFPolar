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
include(${NATID_SDK_ROOT}/DevEnv/natGUI.cmake)
include(${NATID_SDK_ROOT}/DevEnv/DataProvider.cmake)

file(GLOB PROJECT_SOURCES ${CMAKE_CURRENT_LIST_DIR}/*.cpp)
file(GLOB PROJECT_HEADERS ${CMAKE_CURRENT_LIST_DIR}/*.h)

file(GLOB PROJECT_INC_TD ${NATID_SDK_INC}/td/*.h)
file(GLOB PROJECT_INC_GUI ${NATID_SDK_INC}/gui/*.h)

add_executable(${SOLUTION_NAME}
    ${PROJECT_HEADERS}
    ${PROJECT_SOURCES}
    ${PROJECT_INC_TD}
    ${PROJECT_INC_GUI}
)

target_compile_definitions(${SOLUTION_NAME}
    PRIVATE PROJECT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

source_group("inc" FILES ${PROJECT_HEADERS})
source_group("src" FILES ${PROJECT_SOURCES})
source_group("inc\\td" FILES ${PROJECT_INC_TD})
source_group("inc\\gui" FILES ${PROJECT_INC_GUI})

target_link_libraries(${SOLUTION_NAME}
    debug ${MU_LIB_DEBUG} optimized ${MU_LIB_RELEASE}
    debug ${MATRIX_LIB_DEBUG} optimized ${MATRIX_LIB_RELEASE}
    debug ${NATGUI_LIB_DEBUG} optimized ${NATGUI_LIB_RELEASE}
    debug ${DP_LIB_DEBUG} optimized ${DP_LIB_RELEASE}
)

setTargetPropertiesForGUIApp(${SOLUTION_NAME} "")

setIDEPropertiesForGUIExecutable(${SOLUTION_NAME} ${CMAKE_CURRENT_LIST_DIR})

setPlatformDLLPath(${SOLUTION_NAME})

# Copy input data folder next to executable.
add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/data
)

# Create and copy res folder next to executable.
add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/res
)

add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/res
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/res
)

# Copy required natID DLL files next to executable.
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

add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${NATID_SDK_ROOT}/bin/mainUtilsD.dll
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/mainUtilsD.dll
)

add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${NATID_SDK_ROOT}/bin/natGUID.dll
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>/natGUID.dll
)

add_custom_command(TARGET ${SOLUTION_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${NATID_SDK_ROOT}/bin/GTK
            $<TARGET_FILE_DIR:${SOLUTION_NAME}>
)