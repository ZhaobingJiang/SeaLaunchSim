#
# Original author: Jiaqing "Lance" Wang <jiaqing.wang@sjtu.edu.cn>
# National Key Laboratory of Unmanned Aerial Vehicle Technology
#
cmake_minimum_required(VERSION 3.0.2)
project(sealaunch_gazebo)

find_package(catkin REQUIRED)
catkin_package()

# Install the entire models/ and worlds/ directories into the share directory
install(
  DIRECTORY models worlds
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
)

