#
# Original author: Jiaqing "Lance" Wang <jiaqing.wang@sjtu.edu.cn>
# National Key Laboratory of Unmanned Aerial Vehicle Technology
#
cmake_minimum_required(VERSION 2.8.3)

project(sealaunch_rocket)

find_package(catkin REQUIRED)

catkin_package()

find_package(roslaunch)

foreach(dir config launch meshes urdf)
	install(DIRECTORY ${dir}/
		DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}/${dir})
endforeach(dir)
