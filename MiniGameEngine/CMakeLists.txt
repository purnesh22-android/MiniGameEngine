cmake_minimum_required(VERSION 3.10)
project(asteroid_shooter)
set(CMAKE_CXX_STANDARD 17)
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
add_executable(mini_asteroids src/mini_asteroid_engine.cpp)

# Newer SDL2_image packages export targets; older ones only set variables.
if(TARGET SDL2_image::SDL2_image)
    target_link_libraries(mini_asteroids SDL2_image::SDL2_image)
else()
    target_link_libraries(mini_asteroids ${SDL2_IMAGE_LIBRARIES})
    target_include_directories(mini_asteroids PRIVATE ${SDL2_IMAGE_INCLUDE_DIRS})
endif()
if(TARGET SDL2::SDL2)
    target_link_libraries(mini_asteroids SDL2::SDL2)
else()
    target_link_libraries(mini_asteroids ${SDL2_LIBRARIES})
    target_include_directories(mini_asteroids PRIVATE ${SDL2_INCLUDE_DIRS})
endif()

# Copy the images next to the executable so the game can find them.
add_custom_command(TARGET mini_asteroids POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:mini_asteroids>/assets)
