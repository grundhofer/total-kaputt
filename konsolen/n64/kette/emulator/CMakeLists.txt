# n64pruef: Pruefprogramm ohne Fenster und ohne Ton, gebunden an den N64-Kern von ares.
# ares-v148.patch haengt diesen Ordner (Schalter ZUSATZ) an den ares-Bau, setzt zwei Haken
# in den RDP und berichtigt Speicher- und Cachezeiten nach Messungen an einer Konsole.
add_executable(n64pruef n64pruef.cpp)
target_link_libraries(n64pruef PRIVATE ares::ares ares::nall libco z)
target_include_directories(
  n64pruef PRIVATE
  ${CMAKE_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/ares/n64/vulkan/parallel-rdp/parallel-rdp
  ${CMAKE_SOURCE_DIR}/ares/n64/vulkan/parallel-rdp/volk
  ${CMAKE_SOURCE_DIR}/ares/n64/vulkan/parallel-rdp/vulkan
  ${CMAKE_SOURCE_DIR}/ares/n64/vulkan/parallel-rdp/vulkan-headers/include
  ${CMAKE_SOURCE_DIR}/ares/n64/vulkan/parallel-rdp/util
  ${CMAKE_SOURCE_DIR}/thirdparty
)
target_compile_definitions(
  n64pruef PRIVATE
  MOLTENVK="${CMAKE_SOURCE_DIR}/.deps/ares-deps-macos-universal/lib/libMoltenVK.dylib"
)
