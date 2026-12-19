#
# Original author: Jiaqing "Lance" Wang <jiaqing.wang@sjtu.edu.cn>
# National Key Laboratory of Unmanned Aerial Vehicle Technology
#
cmake_minimum_required(VERSION 3.10)
project(sealaunch_plugins LANGUAGES CXX)
file(GLOB ASV_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc")

# Drop tests and plugin demos from the sources:
list(FILTER ASV_SRCS EXCLUDE REGEX "_TEST\\.cc$")
list(FILTER ASV_SRCS EXCLUDE REGEX "/GzTestRunner\\.cc$")
list(FILTER ASV_SRCS EXCLUDE REGEX "/TestRunner\\.cc$")
list(FILTER ASV_SRCS EXCLUDE REGEX "/HydrodynamicsPlugin\\.cc$")
list(FILTER ASV_SRCS EXCLUDE REGEX "/WavefieldModelPlugin\\.cc$")
list(FILTER ASV_SRCS EXCLUDE REGEX "/WavefieldVisualPlugin\\.cc$")

# Then use ASV_SRCS when creating the target, e.g.:
# add_library(asv_wave_sim_gazebo_plugins SHARED ${ASV_SRCS})
add_compile_definitions(TBB_SUPPRESS_DEPRECATED_MESSAGES=1)
add_compile_options(-Wno-deprecated-declarations)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)   

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release Debug RelWithDebInfo" FORCE)
endif()

add_compile_options(
  -Wall -Wextra -Wpedantic
  $<$<CONFIG:Release>:-O3>
)


find_package(gazebo 11 REQUIRED)
find_package(Boost  REQUIRED COMPONENTS system filesystem thread)
find_package(TBB REQUIRED)
find_package(CGAL REQUIRED) # <--- Add this line here
find_package(gazebo_ros REQUIRED)
find_package(gazebo_plugins REQUIRED)
find_package(catkin REQUIRED COMPONENTS
  roscpp
  gazebo_msgs
  gazebo_ros
  rotors_comm
  rotors_gazebo_plugins
  uuv_gazebo_plugins       
  uuv_gazebo_ros_plugins_msgs
  uuv_world_ros_plugins_msgs
  mav_msgs
  message_generation
)

find_package(Protobuf REQUIRED)
set(PROTOBUF_IMPORT_DIRS "")
set(GAZEBO_MSG_INCLUDE_DIRS "")
foreach(ITR ${GAZEBO_INCLUDE_DIRS})
  if(ITR MATCHES ".*gazebo-[0-9.]+$")
    list(APPEND PROTOBUF_IMPORT_DIRS "${ITR}/gazebo/msgs/proto")
    list(APPEND GAZEBO_MSG_INCLUDE_DIRS "${ITR}/gazebo/msgs")
  endif()
endforeach()
message(STATUS "PROTOBUF_IMPORT_DIRS = ${PROTOBUF_IMPORT_DIRS}")
include_directories(${GAZEBO_MSG_INCLUDE_DIRS}
  ${GAZEBO_INCLUDE_DIRS}
  ${catkin_INCLUDE_DIRS})
find_package(nlohmann_json 3.2.0 REQUIRED)
add_service_files(FILES
  GetPhaseSample.srv
  HydrodynamicsForces.srv
  SetWaveParameters.srv
)
generate_messages(
  DEPENDENCIES
    std_msgs
    geometry_msgs  
)

catkin_package(
  LIBRARIES     sealaunch_dynamics
  INCLUDE_DIRS  include
  CATKIN_DEPENDS 
    roscpp  
    gazebo_msgs 
    gazebo_ros 
    uuv_gazebo_ros_plugins_msgs 
    uuv_world_ros_plugins_msgs 
    mav_msgs 
    message_runtime          
    rotors_comm 
    rotors_gazebo_plugins
)

set(THIRD_PARTY_DIR ${PROJECT_SOURCE_DIR}/../third_party)

set(SEALAUNCH_INCLUDE_DIRS
  ${GAZEBO_INCLUDE_DIRS}
  ${Boost_INCLUDE_DIRS}
  ${catkin_INCLUDE_DIRS}
  ${PROJECT_SOURCE_DIR}/include
  ${THIRD_PARTY_DIR}/rotors_simulator/rotors_gazebo_plugins/include
  ${THIRD_PARTY_DIR}/asv_wave_sim/asv_wave_sim_gazebo_plugins/include
  ${THIRD_PARTY_DIR}/uuv_simulator-noetic/uuv_gazebo_plugins/uuv_gazebo_plugins/include
  ${THIRD_PARTY_DIR}/uuv_simulator-noetic/uuv_gazebo_plugins/uuv_gazebo_ros_plugins/include
  ${THIRD_PARTY_DIR}/uuv_simulator-noetic/uuv_gazebo_plugins/uuv_gazebo_ros_plugins_msgs/include
)


set(LIB_OUTPUT_DIR ${CATKIN_DEVEL_PREFIX}/${CATKIN_PACKAGE_LIB_DESTINATION})

include(GNUInstallDirs)
if(NOT DEFINED GAZEBO_PLUGIN_INSTALL_DIR)
  set(GAZEBO_PLUGIN_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR})
endif()
add_library(sealaunch_dynamics STATIC
  src/sealaunch_underwaterHydrodynamicsPlugin.cc
  src/nuuv_buoyantObject.cc 
)
target_include_directories(sealaunch_dynamics PUBLIC ${SEALAUNCH_INCLUDE_DIRS})
target_link_libraries(sealaunch_dynamics PUBLIC ${GAZEBO_LIBRARIES} ${Boost_LIBRARIES} TBB::tbb)
add_dependencies(sealaunch_dynamics 
  ${PROJECT_NAME}_generate_messages_cpp 
  ${catkin_EXPORTED_TARGETS}
)
set_target_properties(sealaunch_dynamics PROPERTIES
  POSITION_INDEPENDENT_CODE ON        
  ARCHIVE_OUTPUT_DIRECTORY  ${LIB_OUTPUT_DIR}
)

install(TARGETS sealaunch_dynamics
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})


function(link_plugin_common target)
  set(EXTRA_LIBS ${ARGN})  
  target_include_directories(${target} PUBLIC ${SEALAUNCH_INCLUDE_DIRS})
  target_link_libraries(${target}
    PUBLIC ${EXTRA_LIBS} ${GAZEBO_LIBRARIES} ${Boost_LIBRARIES} ${catkin_LIBRARIES} 
  )
  #target_compile_definitions(${target} PRIVATE GZ_PLUGIN_VISIBLE)
  set_target_properties(${target} PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${LIB_OUTPUT_DIR}
  )
  install(TARGETS ${target}
          LIBRARY DESTINATION ${GAZEBO_PLUGIN_INSTALL_DIR})
endfunction()
# 4.5 ASV wave-sim core (static + PIC, exclude *_TEST.cc and ASV plugins)
set(ASV_DIR ${THIRD_PARTY_DIR}/asv_wave_sim/asv_wave_sim_gazebo_plugins)
set(ASV_SRC ${ASV_DIR}/src)

add_library(asv_wave_core STATIC
  ${ASV_SRC}/Utilities.cc
  ${ASV_SRC}/Convert.cc
  ${ASV_SRC}/Grid.cc
  # ${ASV_SRC}/Wavefield.cc      <--- REMOVE OR COMMENT OUT
  ${ASV_SRC}/WavefieldEntity.cc
  ${ASV_SRC}/Geometry.cc
  ${ASV_SRC}/MeshTools.cc
  ${ASV_SRC}/Algorithm.cc
  # ${ASV_SRC}/Physics.cc        <--- REMOVE OR COMMENT OUT
  ${ASV_SRC}/Gazebo.cc
  ${ASV_SRC}/PhysicalConstants.cc
  
  # ADD YOUR CUSTOM FILES HERE INSTEAD:
  ${CMAKE_CURRENT_SOURCE_DIR}/src/nasv_physics.cc
  ${CMAKE_CURRENT_SOURCE_DIR}/src/nasv_waveField.cc
  ${CMAKE_CURRENT_SOURCE_DIR}/src/sealaunch_getWavefield.cc
)
set_target_properties(asv_wave_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(asv_wave_core PUBLIC
  ${ASV_DIR}/include
  ${SEALAUNCH_INCLUDE_DIRS})

# Quiet some third-party warnings (optional)
target_compile_definitions(asv_wave_core PRIVATE TBB_SUPPRESS_DEPRECATED_MESSAGES=1)
target_compile_options(asv_wave_core PRIVATE -Wno-deprecated-declarations)

target_link_libraries(asv_wave_core PUBLIC
  ${GAZEBO_LIBRARIES} ${Boost_LIBRARIES})


# 5.1 HydrodynamicsPlugin
add_library(sealaunch_surface_plugin SHARED
  src/sealaunch_surfacePlugin.cc
  src/nasv_physics.cc
)
link_plugin_common(sealaunch_surface_plugin sealaunch_dynamics asv_wave_core)

# 5.2 Motor Model
add_library(sealaunch_motor_model SHARED
  src/sealaunch_motorModel.cpp
  src/sealaunch_getWavefield.cc        # <- add this
  src/nasv_waveField.cc            # <- include this too if needed
)


link_plugin_common(sealaunch_motor_model)
target_link_libraries(sealaunch_motor_model PUBLIC 
  sealaunch_dynamics
  asv_wave_core 
)


set(ROTORS_ROOT     ${THIRD_PARTY_DIR}/rotors_simulator/rotors_gazebo_plugins)
set(ROTORS_MSGS_DIR ${ROTORS_ROOT}/msgs)


file(GLOB ROTORS_PB_SRCS "${ROTORS_MSGS_DIR}/*.pb.cc")

if(ROTORS_PB_SRCS)
  message(STATUS "[sealaunch_motor_model] Using pre-generated pb sources in: ${ROTORS_MSGS_DIR}")
  target_sources(sealaunch_motor_model PRIVATE ${ROTORS_PB_SRCS})

  target_include_directories(sealaunch_motor_model PRIVATE "${ROTORS_MSGS_DIR}")

else()
  message(STATUS "[sealaunch_motor_model] Generating pb sources from ALL .proto in: ${ROTORS_MSGS_DIR}")

  file(GLOB ROTORS_PROTO_FILES "${ROTORS_MSGS_DIR}/*.proto")
  if(NOT ROTORS_PROTO_FILES)
    message(FATAL_ERROR "No .proto files found in ${ROTORS_MSGS_DIR}")
  endif()

  if(NOT Protobuf_FOUND)
    find_package(Protobuf REQUIRED)
  endif()

list(APPEND PROTOBUF_IMPORT_DIRS "${ROTORS_MSGS_DIR}")
list(REMOVE_DUPLICATES PROTOBUF_IMPORT_DIRS)
message(STATUS "[sealaunch_motor_model] PROTOBUF_IMPORT_DIRS = ${PROTOBUF_IMPORT_DIRS}")

  set(PROTOBUF_GENERATE_CPP_APPEND_PATH TRUE) 
  PROTOBUF_GENERATE_CPP(ROTORS_PROTO_SRCS ROTORS_PROTO_HDRS ${ROTORS_PROTO_FILES})

  target_sources(sealaunch_motor_model PRIVATE ${ROTORS_PROTO_SRCS})

  target_include_directories(sealaunch_motor_model
    PRIVATE
      "${CMAKE_CURRENT_BINARY_DIR}"   
      "${ROTORS_MSGS_DIR}"           
  )

endif()


if (TARGET protobuf::libprotobuf)
  target_link_libraries(sealaunch_motor_model PRIVATE protobuf::libprotobuf)
else()
  target_link_libraries(sealaunch_motor_model PRIVATE ${PROTOBUF_LIBRARIES})
endif()


target_link_options(sealaunch_motor_model PRIVATE -Wl,--no-undefined)


# add_dependencies(sealaunch_motor_model gz_std_msgs ${catkin_EXPORTED_TARGETS})
add_dependencies(sealaunch_motor_model ${catkin_EXPORTED_TARGETS})


# 5.3 Robot State Plugin
add_library(sealaunch_robot_state_plugin SHARED
  src/sealaunch_robotStatePlugin.cc
)
link_plugin_common(sealaunch_robot_state_plugin)
target_link_libraries(sealaunch_robot_state_plugin PUBLIC sealaunch_dynamics)

# 5.4 Terrain Detector
add_library(sealaunch_terrain_detector_plugin SHARED
  src/sealaunch_terrainDetectorPlugin.cpp
)
link_plugin_common(sealaunch_terrain_detector_plugin)
target_link_libraries(sealaunch_terrain_detector_plugin PUBLIC sealaunch_dynamics)

# 5.5 Wheel Efficiency Plugin (with wavefield support)
add_library(sealaunch_wheel_efficiency_plugin SHARED
  src/sealaunch_wheelEfficiency.cpp
  src/sealaunch_getWavefield.cc      
  src/nasv_waveField.cc         
)
link_plugin_common(sealaunch_wheel_efficiency_plugin)
target_link_libraries(sealaunch_wheel_efficiency_plugin 
  PUBLIC 
    sealaunch_dynamics
    asv_wave_core
)
add_dependencies(sealaunch_wheel_efficiency_plugin ${catkin_EXPORTED_TARGETS})
# 5.6 Wavefield Model
add_library(sealaunch_wavefieldmodel_plugin SHARED
  src/nasv_wavefieldModelPlugin.cc
  src/sealaunch_getWavefield.cc         
  src/nasv_waveField.cc
)
link_plugin_common(sealaunch_wavefieldmodel_plugin)
target_link_libraries(sealaunch_wavefieldmodel_plugin
  PUBLIC sealaunch_dynamics asv_wave_core
  PRIVATE gazebo_transport ${GAZEBO_LIBRARIES})

# 5.7 Under-water Object
add_library(sealaunch_underwater_plugin SHARED
  src/sealaunch_underwaterPlugin.cc
)
link_plugin_common(sealaunch_underwater_plugin)
target_link_libraries(sealaunch_underwater_plugin 
  PUBLIC 
  sealaunch_dynamics
)



add_library(sealaunch_wave_probe_plugin SHARED
  src/sealaunch_waveProbePlugin.cc
  src/sealaunch_getWavefield.cc
  src/nasv_waveField.cc
)


add_dependencies(sealaunch_wave_probe_plugin 
  ${${PROJECT_NAME}_EXPORTED_TARGETS}  
  ${catkin_EXPORTED_TARGETS}         
)

target_include_directories(sealaunch_wave_probe_plugin
  PRIVATE
    ${catkin_INCLUDE_DIRS}
    ${GAZEBO_INCLUDE_DIRS}
    ${PROJECT_SOURCE_DIR}/include 
    ${SEALAUNCH_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/asv_wave_sim/asv_wave_sim_gazebo_plugins/include
)

target_link_libraries(sealaunch_wave_probe_plugin
  PRIVATE
    ${catkin_LIBRARIES}
    ${GAZEBO_LIBRARIES}
    nlohmann_json::nlohmann_json
)


# 5.5 Transmedia DragPlugin
add_library(sealaunch_transmedia_drag_plugin SHARED src/sealaunch_transmediaDragPlugin.cc)
add_dependencies(sealaunch_transmedia_drag_plugin ${catkin_EXPORTED_TARGETS})
target_include_directories(sealaunch_transmedia_drag_plugin
  PRIVATE
    ${catkin_INCLUDE_DIRS}
    ${GAZEBO_INCLUDE_DIRS}
    ${PROJECT_SOURCE_DIR}/include   
)
target_link_libraries(sealaunch_transmedia_drag_plugin
  PRIVATE
    ${catkin_LIBRARIES}
    ${GAZEBO_LIBRARIES}
    nlohmann_json::nlohmann_json
)

add_library(sealaunch_buoyant_object_plugin SHARED
  src/nuuv_buoyantObject.cc      
)
link_plugin_common(sealaunch_buoyant_object_plugin)
target_link_libraries(sealaunch_buoyant_object_plugin PUBLIC sealaunch_dynamics)


add_library(sealaunch_wavefield_plugin SHARED
  src/nasv_waveField.cc
  src/sealaunch_getWavefield.cc        
)
link_plugin_common(sealaunch_wavefield_plugin sealaunch_dynamics asv_wave_core )

target_include_directories(sealaunch_wavefield_plugin
  PRIVATE
    ${GAZEBO_INCLUDE_DIRS}
)


# 5.9 Phase Switch Plugin
# 5.9 Phase Switch Plugin
add_library(sealaunch_phase_switch_plugin SHARED
  src/sealaunch_phaseSwitchPlugin.cc
)

link_plugin_common(sealaunch_phase_switch_plugin)
target_link_libraries(sealaunch_phase_switch_plugin PUBLIC sealaunch_dynamics)
add_dependencies(sealaunch_phase_switch_plugin ${catkin_EXPORTED_TARGETS})
# ==============================================================================
# 5.X MAVLink Interface Plugin (sealaunch_mavlink_interface)
# ==============================================================================

# 1. Find Eigen3 (the sources use <Eigen/Eigen>)
find_package(Eigen3 REQUIRED)

# 2. Find the MAVLink headers
# Try the standard lookup first, then fall back to the default ROS install path
find_package(mavlink QUIET)
if(mavlink_FOUND)
  set(MAVLINK_INCLUDE_DIRS ${mavlink_INCLUDE_DIRS})
elseif(EXISTS /opt/ros/$ENV{ROS_DISTRO}/include/mavlink/v2.0/)
  set(MAVLINK_INCLUDE_DIRS "/opt/ros/$ENV{ROS_DISTRO}/include/mavlink/v2.0/")
else()
  message(FATAL_ERROR "MAVLink headers not found! Please install ros-$ENV{ROS_DISTRO}-mavlink")
endif()
message(STATUS "[sealaunch_mavlink_interface] MAVLINK_INCLUDE_DIRS = ${MAVLINK_INCLUDE_DIRS}")

# 3. Define the MAVLink plugin target
# Note: the original version relies on src/geo_mag_declination.cpp to compute magnetic declination.
# If you also have this file in your src/ directory, uncomment the line below!
add_library(sealaunch_mavlink_interface SHARED
  src/sealaunch_mavlink_interface.cpp
  src/geo_mag_declination.cpp 
)

# 4. Use the custom common link helper function
link_plugin_common(sealaunch_mavlink_interface)

# 5. Add the specific header search paths
target_include_directories(sealaunch_mavlink_interface PRIVATE
  ${MAVLINK_INCLUDE_DIRS}
  ${EIGEN3_INCLUDE_DIRS}
  "${ROTORS_MSGS_DIR}"           # to locate the .pb.h headers
  "${CMAKE_CURRENT_BINARY_DIR}"  # to locate the dynamically generated protobuf headers
)

# 6. Link the Protobuf library
if (TARGET protobuf::libprotobuf)
  target_link_libraries(sealaunch_mavlink_interface PRIVATE protobuf::libprotobuf)
else()
  target_link_libraries(sealaunch_mavlink_interface PRIVATE ${PROTOBUF_LIBRARIES})
endif()

# 7. Link the core dynamics library and add the ROS dependencies
target_link_libraries(sealaunch_mavlink_interface PUBLIC sealaunch_dynamics)
add_dependencies(sealaunch_mavlink_interface ${catkin_EXPORTED_TARGETS})

# 8. [Critical] Handle the Protobuf source file dependency
# Because sealaunch_mavlink_interface uses protobuf messages such as CommandMotorSpeed,
# following the same approach as sealaunch_motor_model earlier, we must also compile the generated .pb.cc files,
# otherwise an undefined reference error will occur.
if(ROTORS_PB_SRCS)
  target_sources(sealaunch_mavlink_interface PRIVATE ${ROTORS_PB_SRCS})
else()
  target_sources(sealaunch_mavlink_interface PRIVATE ${ROTORS_PROTO_SRCS})
endif()

# 9. Install rule (optional, if you want it included in the install stage)
# install(TARGETS sealaunch_mavlink_interface LIBRARY DESTINATION ${GAZEBO_PLUGIN_INSTALL_DIR})

# 5.10 Unified Hydrodynamics Plugin (NEW)
add_library(sealaunch_unified_plugin SHARED
  src/sealaunch_unified_plugin.cc
)
# Link against common deps, sealaunch_dynamics, and ASV wave core
link_plugin_common(sealaunch_unified_plugin sealaunch_dynamics asv_wave_core CGAL::CGAL)


# Ensure ROS messages are generated before building
add_dependencies(sealaunch_unified_plugin ${catkin_EXPORTED_TARGETS})

# 5.11 Per-step wall-clock timer (world plugin, active only with SEALAUNCH_PROFILE_DIR)
add_library(sealaunch_step_timer_plugin SHARED
  src/sealaunch_stepTimerPlugin.cc
)
link_plugin_common(sealaunch_step_timer_plugin)

# 5.x Vertical-buoy lab hydrodynamics (partial submergence + Gerstner waves)
add_library(sealaunch_buoy_hydro_plugin SHARED
  src/sealaunch_buoy_hydro_plugin.cc
)
link_plugin_common(sealaunch_buoy_hydro_plugin asv_wave_core)

install(TARGETS sealaunch_wave_probe_plugin
                sealaunch_transmedia_drag_plugin
                sealaunch_buoyant_object_plugin
                sealaunch_wavefield_plugin
                sealaunch_phase_switch_plugin
                sealaunch_unified_plugin        # <--- This requires the block above to exist
  LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION})


install(DIRECTORY include/
        DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION})


message(STATUS "")
message(STATUS "----------- SEALAUNCH PLUGINS (multi .so) -----------")
message(STATUS "Build type          : ${CMAKE_BUILD_TYPE}")
message(STATUS "Gazebo include dirs : ${GAZEBO_INCLUDE_DIRS}")
message(STATUS "Install dir (.so)   : ${GAZEBO_PLUGIN_INSTALL_DIR}")
message(STATUS "--------------------------------------------------")
