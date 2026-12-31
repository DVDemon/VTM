set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

add_executable(test_machine_serialization
               serialization/test_machine_serialization.cpp)

target_link_libraries(test_machine_serialization
                      PRIVATE vtm_core Qt${QT_VERSION_MAJOR}::Test)

add_test(NAME test_machine_serialization
         COMMAND test_machine_serialization)

add_executable(test_pathfinder pathfinder/test_pathfinder.cpp)

target_link_libraries(test_pathfinder PRIVATE vtm_core
                                             Qt${QT_VERSION_MAJOR}::Test)

add_test(NAME test_pathfinder COMMAND test_pathfinder)
