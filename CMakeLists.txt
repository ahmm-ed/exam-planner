cmake_minimum_required(VERSION 3.19)
project(ExamPlanner LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

set(PLANNER_SOURCES
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    batchdialog.h
    batchdialog.cpp

    planner.hpp
    data.cpp
    enrollment.cpp
    dates.cpp
    scheduler.cpp
    mostGaps.cpp
)
qt_add_executable(ExamPlanner WIN32 MACOSX_BUNDLE main.cpp ${PLANNER_SOURCES})
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/data")

foreach(csv courses classrooms invigilators)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/data/${csv}.csv"
        "${CMAKE_CURRENT_BINARY_DIR}/data/${csv}.csv"
        COPYONLY
    )
endforeach()

target_link_libraries(ExamPlanner
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS ExamPlanner
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ExamPlanner
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

include(CTest)
if(BUILD_TESTING)
    add_executable(EnrollmentTests tests/enrollment_test.cpp enrollment.cpp)
    target_include_directories(EnrollmentTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(EnrollmentTests PRIVATE Qt::Core)
    add_test(NAME EnrollmentValidation COMMAND EnrollmentTests)
    add_executable(BatchEditorTests tests/batch_editor_test.cpp ${PLANNER_SOURCES})
    target_include_directories(BatchEditorTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(BatchEditorTests PRIVATE Qt::Widgets)
    add_test(NAME BatchEditing COMMAND BatchEditorTests -platform offscreen)
    set_tests_properties(BatchEditing PROPERTIES TIMEOUT 30)
endif()
