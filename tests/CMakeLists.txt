set(data "${PROJECT_SOURCE_DIR}/resources")

foreach(name disks files machine)
    add_executable(test_${name} test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE enemy_files enemy_warnings)
endforeach()

add_test(NAME disks COMMAND test_disks "${data}/disks")
add_test(NAME files COMMAND test_files "${data}/intro")
# Both games in both languages on the emulated Amiga; the first level, one in the middle and the last one.
add_test(NAME enemy1-de COMMAND test_machine "${data}/disks" 1 de 1 17 34)
add_test(NAME enemy1-en COMMAND test_machine "${data}/disks" 1 en 1 10 34)
add_test(NAME enemy2-de COMMAND test_machine "${data}/disks" 2 de 1 15 29)
add_test(NAME enemy2-en COMMAND test_machine "${data}/disks" 2 en 1 20 29)
