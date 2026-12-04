cmake_minimum_required(VERSION 3.21)
project(m3e-qt-style LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Design tokens (tokens/m3e.toml) -> constexpr header, so the style and the CSS themes share one source.
set(TOKENS_TOML ${CMAKE_CURRENT_SOURCE_DIR}/../tokens/m3e.toml)
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/tokens.h
  COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/gen_tokens.py ${TOKENS_TOML} ${CMAKE_BINARY_DIR}/tokens.h
  DEPENDS ${TOKENS_TOML} ${CMAKE_CURRENT_SOURCE_DIR}/gen_tokens.py)

qt_add_plugin(m3estyle CLASS_NAME M3EStylePlugin)
set_target_properties(m3estyle PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/styles)
target_sources(m3estyle PRIVATE src/plugin.cpp src/m3estyle.cpp src/colors.cpp ${CMAKE_BINARY_DIR}/tokens.h)
target_include_directories(m3estyle PRIVATE ${CMAKE_BINARY_DIR} src)
target_link_libraries(m3estyle PRIVATE Qt6::Widgets)
install(TARGETS m3estyle LIBRARY DESTINATION lib/qt-6/plugins/styles)

add_executable(m3e-gallery gallery/main.cpp)
target_link_libraries(m3e-gallery PRIVATE Qt6::Widgets)
install(TARGETS m3e-gallery RUNTIME DESTINATION bin)
