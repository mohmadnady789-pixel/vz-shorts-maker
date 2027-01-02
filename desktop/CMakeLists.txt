set(CMAKE_AUTORCC ON)
find_package(Qt6 6.6 REQUIRED COMPONENTS Widgets Network)

add_executable(vz-shorts-desktop
  src/main.cpp
  src/main_window.cpp src/main_window.hpp
  src/style_gallery.cpp src/style_gallery.hpp
  src/editor_form.cpp src/editor_form.hpp
  src/render_worker.cpp src/render_worker.hpp
  src/result_screen.cpp src/result_screen.hpp
  src/settings.cpp src/settings.hpp
  src/about_licenses.cpp src/about_licenses.hpp
  src/illustrations_qt.cpp
  resources/resources.qrc
  ${VZ_DESKTOP_MOC_SOURCES}
)
set_target_properties(vz-shorts-desktop PROPERTIES OUTPUT_NAME "vz-shorts" AUTOMOC OFF WIN32_EXECUTABLE ON)
target_link_libraries(vz-shorts-desktop PRIVATE vz_core Qt6::Widgets Qt6::Network)
target_compile_features(vz-shorts-desktop PRIVATE cxx_std_17)
set(VZ_APP_VERSION "${PROJECT_VERSION}" CACHE STRING "Version reported by the desktop updater")
target_compile_definitions(vz-shorts-desktop PRIVATE VZ_APP_VERSION="${VZ_APP_VERSION}")

# Explicitly run moc for every QObject header, using the target's Qt include paths
# and compile definitions. AUTOMOC is disabled for this target to avoid duplicates.
qt6_wrap_cpp(VZ_DESKTOP_MOC_SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main_window.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/style_gallery.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/editor_form.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/render_worker.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/result_screen.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/settings.hpp
  TARGET vz-shorts-desktop
)
target_sources(vz-shorts-desktop PRIVATE ${VZ_DESKTOP_MOC_SOURCES})
if(MSVC)
 target_compile_options(vz-shorts-desktop PRIVATE /W4 /permissive- /utf-8)
endif()
install(TARGETS vz-shorts-desktop RUNTIME DESTINATION .)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/styles" DESTINATION .)
include(CTest)
if(BUILD_TESTING)
 find_package(Python3 COMPONENTS Interpreter REQUIRED)
 add_test(NAME vz-desktop-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/desktop_smoke.py" "$<TARGET_FILE:vz-shorts-desktop>" "${PROJECT_SOURCE_DIR}")
endif()
set(CPACK_PACKAGE_NAME "VZ Shorts Maker")
set(CPACK_PACKAGE_VENDOR "VZID")
set(CPACK_PACKAGE_VERSION "${VZ_APP_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "VZ Shorts Maker")
set(CPACK_GENERATOR "ZIP;NSIS")
set(CPACK_NSIS_DISPLAY_NAME "VZ Shorts Maker")
include(CPack)
