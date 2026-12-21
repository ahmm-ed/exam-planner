cmake_minimum_required(VERSION 3.19)
project(ExamPlanner LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(ExamPlanner WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mainwindow.ui
    src/batchdialog.h
    src/batchdialog.cpp

    src/planner.hpp
    src/courses.cpp
    src/resources.cpp
    src/resources.h
    src/resourceeditor.cpp
    src/enrollmentchecks.cpp
    src/examdates.cpp
    src/scheduler.cpp
    src/creditWeighted.cpp
    src/analyzer.cpp
)

qt_add_resources(ExamPlanner app_icons
    PREFIX "/"
    FILES assets/exam-planner.png
)
if(WIN32)
    # Keep Qt include paths with spaces out of the MinGW resource compiler.
    add_library(windows_icon OBJECT assets/exam-planner.rc)
    set_target_properties(windows_icon PROPERTIES AUTOMOC OFF AUTOUIC OFF)
    set_source_files_properties(assets/exam-planner.rc PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/exam-planner.ico")
    target_sources(ExamPlanner PRIVATE $<TARGET_OBJECTS:windows_icon>)
endif()

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/data")

foreach(csv courses classrooms invigilators)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/data/${csv}.csv"
        "${CMAKE_CURRENT_BINARY_DIR}/data/${csv}.csv"
        COPYONLY
    )
endforeach()

target_link_libraries(ExamPlanner PRIVATE Qt::Widgets)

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
