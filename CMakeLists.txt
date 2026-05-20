cmake_minimum_required(VERSION 3.20)
project(Tugas_OpenGL LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(EXTERNAL_DIR ${CMAKE_SOURCE_DIR}/external)

# Daftarkan folder include agar bisa di #include di C++
include_directories(
    src
    ${EXTERNAL_DIR}/include
)

# SEKARANG KITA DAFTARKAN FILE SECARA EKSPLISIT
set(SOURCES 
    src/main.cpp
    src/glad.c
    src/Shader.h
    src/Mesh.h
    src/Model.h
)

# Buat file executable (.exe)
add_executable(${PROJECT_NAME} ${SOURCES})

# Hubungkan file .lib ke proyek
target_link_libraries(${PROJECT_NAME}
    ${EXTERNAL_DIR}/lib/glfw3.lib
    ${EXTERNAL_DIR}/lib/assimp-vc145-mt.lib  # <-- Pastikan nama file .lib Assimp-mu sudah sama
    OpenGL32.lib
)

# Abaikan konflik default library dari MSVC (menghindari warning/error LNK4098)
# if(MSVC)
#     target_link_options(${PROJECT_NAME} PRIVATE /NODEFAULTLIB:MSVCRT)
# endif()

# TAMBAHKAN DUA BARIS INI DI PALING BAWAH:
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets
)