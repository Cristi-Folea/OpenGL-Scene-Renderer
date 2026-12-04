cmake_minimum_required(VERSION 4.3)
project(Proiect_OpenGL)

set(CMAKE_CXX_STANDARD 20)

find_package(glm CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)



add_executable(Proiect_OpenGL main.cpp Shader.cpp stb_image.cpp tiny_obj_loader.cpp Model3D.cpp Mesh.cpp Camera.cpp
        Grass.cpp
        Grass.h)
target_link_libraries(Proiect_OpenGL PRIVATE glm::glm glfw GLEW::GLEW)




