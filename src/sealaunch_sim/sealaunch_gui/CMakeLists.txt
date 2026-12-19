cmake_minimum_required(VERSION 3.10)
project(sealaunch_gui LANGUAGES CXX)

add_compile_options(-Wall -Wextra -Wno-deprecated-declarations)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(catkin REQUIRED)
find_package(gazebo 11 REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets)

catkin_package()

# Ogre 1.9 ships the Overlay component headers under <OGRE>/Overlay.
include_directories(${GAZEBO_INCLUDE_DIRS} /usr/include/OGRE/Overlay
                    ${Qt5Core_INCLUDE_DIRS} ${Qt5Gui_INCLUDE_DIRS} ${Qt5Widgets_INCLUDE_DIRS})
find_library(OGRE_OVERLAY_LIBRARY NAMES OgreOverlay
             PATHS /usr/lib/x86_64-linux-gnu /usr/lib)

add_library(sealaunch_gui SHARED src/sealaunch_hud_plugin.cc)
target_link_libraries(sealaunch_gui ${GAZEBO_LIBRARIES} ${OGRE_OVERLAY_LIBRARY}
                      Qt5::Core Qt5::Gui Qt5::Widgets)

# Keep a copy in the package's lib/ directory so launch files can reference it as
# $(find sealaunch_gui)/lib/libsealaunch_gui.so in both devel and install layouts.
add_custom_command(TARGET sealaunch_gui POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/lib
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:sealaunch_gui> ${CMAKE_CURRENT_SOURCE_DIR}/lib/libsealaunch_gui.so)

add_library(sealaunch_wavegui SHARED src/sealaunch_wavegui_plugin.cc)
target_link_libraries(sealaunch_wavegui ${GAZEBO_LIBRARIES} ${OGRE_OVERLAY_LIBRARY}
                      Qt5::Core Qt5::Gui Qt5::Widgets)
add_custom_command(TARGET sealaunch_wavegui POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/lib
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:sealaunch_wavegui> ${CMAKE_CURRENT_SOURCE_DIR}/lib/libsealaunch_wavegui.so)

install(TARGETS sealaunch_gui LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION})
install(TARGETS sealaunch_wavegui LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION})
