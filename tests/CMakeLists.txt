set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Test Gui Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test Gui Svg)

get_target_property(_vtm_qt_core_type Qt${QT_VERSION_MAJOR}::Core TYPE)
if(_vtm_qt_core_type STREQUAL "STATIC_LIBRARY")
  set(VTM_QT_STATIC ON)
else()
  set(VTM_QT_STATIC OFF)
endif()

add_executable(test_machine_serialization
               serialization/test_machine_serialization.cpp)

target_link_libraries(test_machine_serialization
                      PRIVATE vtm_core Qt${QT_VERSION_MAJOR}::Test)

if(VTM_QT_STATIC AND QT_VERSION_MAJOR EQUAL 6)
  # The serialization test creates a QApplication and runs headless.
  qt_import_plugins(test_machine_serialization
                    NO_DEFAULT
                    INCLUDE Qt6::QOffscreenIntegrationPlugin)
endif()

add_test(NAME test_machine_serialization
         COMMAND test_machine_serialization)

add_executable(test_pathfinder pathfinder/test_pathfinder.cpp)

target_link_libraries(test_pathfinder PRIVATE vtm_core
                                             Qt${QT_VERSION_MAJOR}::Test)

if(VTM_QT_STATIC AND QT_VERSION_MAJOR EQUAL 6)
  # QTEST_APPLESS_MAIN: no GUI or platform plugin is needed.
  qt_import_plugins(test_pathfinder NO_DEFAULT)
endif()

add_test(NAME test_pathfinder COMMAND test_pathfinder)
