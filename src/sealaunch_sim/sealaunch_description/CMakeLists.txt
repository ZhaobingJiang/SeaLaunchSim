#
# Original author: Jiaqing "Lance" Wang <jiaqing.wang@sjtu.edu.cn>
# National Key Laboratory of Unmanned Aerial Vehicle Technology
#
cmake_minimum_required(VERSION 3.0.2)
project(sealaunch_description)

find_package(catkin REQUIRED COMPONENTS xacro)

catkin_package()

# Install models / URDF / Xacro / meshes / textures / launch and other resources
# (add or remove entries to match your actual directory layout)
install(DIRECTORY
  sealaunch_mini/
  sealaunch_rocket/
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
  USE_SOURCE_PERMISSIONS
  PATTERN ".git" EXCLUDE
  PATTERN ".svn" EXCLUDE
)

