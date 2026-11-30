# =============================================================================
#  单元测试工程（逐行注释版）
# -----------------------------------------------------------------------------
#  由根 CMakeLists.txt 在 Utils_BUILD_TESTS 打开时通过 add_subdirectory(tests) 引入。
#  测试源文件自带 main()，这里不依赖 GoogleTest，离线也能直接编。
# =============================================================================

add_executable(UtilsTests # 定义测试可执行文件：Windows 出 UtilsTests.exe
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp # 唯一测试源文件，内部自带 main() 函数
) # add_executable 结束

target_link_libraries(UtilsTests PRIVATE # 链接依赖：PRIVATE 表示只给测试用，不向外传导
    jyoushitou::Utils # 库目标：同仓库内用别名目标，静态库 / 动态库都适用，无需区分
    Threads::Threads # 线程库：测试里用到线程相关接口时保证能链接（与库本体保持一致）
) # 链接依赖结束

add_test(NAME UtilsTests # 注册 CTest 用例：名字 UtilsTests
    COMMAND UtilsTests # 运行该目标：ctest 会执行生成的可执行文件
) # add_test 结束
# 说明：enable_testing() 已在根 CMakeLists.txt 中调用，这里无需重复。

add_custom_command(TARGET UtilsTests POST_BUILD # 测试程序构建完成后执行（POST_BUILD）
    COMMAND ${CMAKE_COMMAND} -E copy_if_different # 用 CMake 自带的复制命令：内容不同才复制，避免无谓改动时间戳
            $<TARGET_FILE:Utils> # 库本体的真实文件：动态库时是 Utils.dll，静态库时是 Utils.lib
            $<TARGET_FILE_DIR:UtilsTests> # 测试程序所在目录：ctest 能直接找到 DLL 并运行
) # 自定义命令结束
