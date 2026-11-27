# SPDX-License-Identifier: BSD-2-Clause

add_executable(test_version test_version.c)
target_link_libraries(test_version PRIVATE apvrtp::apvrtp)
set_target_properties(test_version PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
add_test(NAME version COMMAND test_version)
