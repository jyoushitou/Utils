# 示例工程：演示 Utils 的服务配置、分级日志、字符串工具与优雅退出
add_executable(UtilsDemo ${CMAKE_CURRENT_SOURCE_DIR}/demo.cpp)

# MSVC：源码/执行字符集统一 UTF-8；否则示例里的中文按系统 GBK 编译，
# 而 Utils::init() 把控制台设成 UTF-8，库输出正常、示例输出乱码
if(MSVC)
    target_compile_options(UtilsDemo PRIVATE /utf-8)
endif()

# 同仓库内直接用别名目标，静态库 / 动态库都适用
target_link_libraries(UtilsDemo PRIVATE jyoushitou::Utils)

# 把示例配置复制到 exe 旁边：运行 demo 时 init() 会自动读取 service.txt
add_custom_command(TARGET UtilsDemo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/service.txt
            $<TARGET_FILE_DIR:UtilsDemo>/service.txt
)

# VS 调试时把工作目录设为 exe 所在目录，保证能找到 service.txt
set_target_properties(UtilsDemo PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:UtilsDemo>"
)
