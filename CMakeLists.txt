# =============================================================================
#  Utils 库的构建脚本（逐行注释版）
# -----------------------------------------------------------------------------
#  本文件做三件事：
#    1. 按 BUILD_SHARED_LIBS 决定编静态库还是动态库
#    2. 生成动态库所需的导出宏头文件 UtilsExport.h
#    3. install 到指定前缀，并导出 jyoushitou-utils-config.cmake 供 find_package(jyoushitou-utils) 使用
#
#  常用命令：
#    cmake -S . -B build                                  # 配置（默认静态库）
#    cmake -S . -B build -DBUILD_SHARED_LIBS=ON           # 配置为动态库
#    cmake --build build --config Release                 # 构建（VS 等多配置生成器要带 --config）
#    cmake --install build --prefix out --config Release   # 安装
# =============================================================================


# -----------------------------------------------------------------------------
# 0. 基础信息
# -----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.16) # 最低版本要求：install(EXPORT)、GenerateExportHeader 等特性自 3.16 起稳定；低于此值直接报错终止

# 版本号规则（语义化版本，格式 v主版本.功能版本.修复版本）：
#   · 每新增一个功能：第二位 +1（如 1.0.0 → 1.1.0）
#   · 每修复一个 bug：第三位 +1（如 1.1.0 → 1.1.1）
#   · 不兼容的大改：第一位 +1，由人工判断
# 改动这里后必须同步两处，否则 vcpkg 包与库内自述版本会不一致：
#   1) ports/jyoushitou-utils/vcpkg.json 的 "version"
#   2) 提交后打标签：git tag v3.0.2

project(Utils # 项目名：决定 Utils_SOURCE_DIR、Utils_BINARY_DIR 等变量，也是包名
    VERSION 3.0.2 # 项目版本号（v3.0.2：File/Json、Find、Stream 与进制识别）
    DESCRIPTION "I/O、时间与优雅退出的工具库" # 项目描述：会写进包配置，供使用方 IDE 展示
    HOMEPAGE_URL "" # 项目主页：暂空（有官网或仓库地址时可填 https://github.com/jyoushitou/Utils）
    LANGUAGES CXX # 只启用 C++：纯 C++ 库无需 C 编译器，也避免多余的工具链检查
) # project() 结束

# 包身份（vcpkg 端口名 = CMake 查找名）：
#   vcpkg 的包名只允许小写字母、数字和连字符（不允许下划线），所以用 jyoushitou-utils；
#   CMake 侧保持同名，上位工程写 find_package(jyoushitou-utils CONFIG REQUIRED)。
#   链接目标是 jyoushitou::Utils（库目标名仍为 Utils）。
set(UTILS_PACKAGE_NAME "jyoushitou-utils")

include(GNUInstallDirs) # 引入 GNU 标准安装目录变量：CMAKE_INSTALL_LIBDIR / BINDIR / INCLUDEDIR / DATAROOTDIR 均由它提供


# -----------------------------------------------------------------------------
# 1. 构建类型与全局开关（只在顶层构建时设置，避免污染父工程）
# -----------------------------------------------------------------------------
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR) # 顶层源目录 == 当前源目录，说明是独立构建
    set(LIB_IS_TOP_LEVEL ON) # 独立构建：可以开启测试、示例等只对本仓库有意义的目标
else() # 否则说明是被父工程 add_subdirectory() 引入
    set(LIB_IS_TOP_LEVEL OFF) # 作为子项目：只出库本体，保持安静，不改父工程的全局设置
endif() # 顶层判定结束

if(NOT DEFINED BUILD_SHARED_LIBS) # 未显式传入时给默认值，避免变量为空导致行为不确定
    set(BUILD_SHARED_LIBS OFF) # 默认构建静态库：使用方无需额外配置，也不会遇到运行时找不到 DLL
endif() # 默认值兜底结束

if(BUILD_SHARED_LIBS) # 按开关决定库类型
    set(UTILS_LIBRARY_TYPE SHARED) # ON：动态库（Windows 出 Utils.dll + 导入库 Utils.lib）
else() # OFF 分支
    set(UTILS_LIBRARY_TYPE STATIC) # OFF：静态库（.lib / .a）
endif() # 库类型分支结束

if(LIB_IS_TOP_LEVEL) # 以下全局默认只在独立构建时设置，避免影响父工程
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # 生成 compile_commands.json：clangd / IDE 靠它做补全与跳转

    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES) # 单配置生成器（Ninja / Makefile）不指定就没有构建类型
        set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE) # 统一兜底为 Release，写入缓存并强制覆盖
    endif() # 构建类型兜底结束

    if(NOT CMAKE_CXX_STANDARD) # 父工程若已指定标准则尊重其设置，这里只做兜底
        set(CMAKE_CXX_STANDARD 17) # 兜底采用 C++17：库内部用到 std::filesystem、inline 变量等
        set(CMAKE_CXX_STANDARD_REQUIRED ON) # 不允许编译器悄悄回退到更低标准
        set(CMAKE_CXX_EXTENSIONS OFF) # 关闭 gnu++17 之类的编译器扩展，保证代码可移植
    endif() # 语言标准兜底结束
endif() # 顶层专属设置结束


# -----------------------------------------------------------------------------
# 2. 目标定义
# -----------------------------------------------------------------------------
set(UTILS_PUBLIC_HEADERS # 公开头文件列表：不参与编译，只用于 IDE 分组与安装
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Exit.h # 优雅退出与停止回调注册
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File.h # 文件模块总入口（Output / Input / Json）
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Dir.h # 目录工具：检查/确保存在/严格创建/可执行目录
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Query.h # 文件查询：存在性/普通文件/文件大小
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Output/Out.h # 文件输出
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Find.h # 文件查找：findFile
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Input/Stream.h # 流式游标：LineCursor
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Json.h # JSON 读写：JsonValue / parse / stringify
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Input/Input.h # 文件读取总入口（readFile + Line/Cursor）
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Input/Line.h # 按行读取：readAllLines / readLine
    ${CMAKE_CURRENT_SOURCE_DIR}/include/File/Input/Cursor.h # 游标读取：readLines
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Log/LogLevel.h # 日志级别枚举
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out.h # 输出模块总入口（Conn / Debug / Log / Release）
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Conn.h # 控制台连接与日志级别/开关/落盘
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Color.h # 控制台输出颜色：ConsoleColor / 级别配色
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Debug/Debug.h # 调试输出
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Debug/Warn.h # Debug 级警告
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Log/Field.h # 日志字段开关：LogField / setLogFields
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Log/Log.h # 日志文件输出：outLog / flushLog / appendLogLine / flushOnCrash
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Out/Release.h # 普通输出
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ServiceID.h # 服务ID总入口（聚合 Id / Config）
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ServiceID/Id.h # 服务ID枚举、名称转换、当前服务编号
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ServiceID/Config.h # 服务配置结构与 service.txt/JSON 读取
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ReturnCode.h # 服务业务返回码枚举
    ${CMAKE_CURRENT_SOURCE_DIR}/include/StringUtils.h # 字符串处理：trim / normalize / unquote / 分词
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/TimeUtils.h # 时间模块总入口
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Conn.h # 时间基础接口
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/ComputeTime.h # 时间差计算：time_t / 时间字符串
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Convert.h # 时间单位换算：毫秒/秒/分/时/天/周
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Year.h # 年
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Month.h # 月
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Day.h # 日
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Hour.h # 时
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Minute.h # 分
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Second.h # 秒
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Time/Millisecond.h # 毫秒
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Utils.h # 库主头文件：I/O、时间、文件、优雅退出
) # 公开头文件列表结束

set(UTILS_SOURCES # 编译源文件列表：真正参与编译的实现文件
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Exit.cpp # 优雅退出实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Dir.cpp # 目录工具实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Query.cpp # 文件查询实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Detail.cpp # 文件模块内部实现（日志状态/缓冲区/文件切换）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Output/Out.cpp # 文件输出实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Find.cpp # 文件查找实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Input/Stream.cpp # 流式游标实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Json.cpp # JSON 解析与序列化实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Input/Input.cpp # readFile 实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Input/Line.cpp # readAllLines / readLine 实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Input/Cursor.cpp # readLines 游标实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Input/Internal.cpp # 文件读取内部工具
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Input/Internal.h # 文件读取内部接口（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/File/Detail.h # 文件模块内部接口（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Conn.cpp # 控制台连接与日志级别/开关/落盘实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Color.cpp # 控制台输出颜色实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Debug/Debug.cpp # 调试输出实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Debug/Warn.cpp # Debug 级警告实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Log/Field.cpp # 日志字段开关实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Log/LogDetail.cpp # 日志文件内部实现（状态/缓冲/文件切换）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Log/LogDetail.h # 日志文件内部接口（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Log/LogFormat.cpp # 日志行拼接实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Log/LogFormat.h # 日志行拼接内部接口（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Log/Log.cpp # 日志文件输出实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/Release.cpp # 普通输出实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Out/OutInternal.h # 输出模块内部接口（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Utils.cpp # 库主实现：I/O、时间、日志、优雅退出
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Id.cpp # 服务ID实现：名称转换与按名反查
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Config.cpp # 服务配置读取与解析实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Apply.cpp # 服务配置应用逻辑实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Apply.h # 服务配置应用逻辑（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Parse.cpp # 服务配置解析：注释剥离/内容解析/行解析
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Parse.h # 服务配置解析逻辑（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Load.cpp # 服务配置文件读取实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Load.h # 服务配置文件读取（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/ConfigInternal.h # 服务配置内部接口（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Key.cpp # 服务配置键名别名判断实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ServiceID/Key.h # 服务配置键名别名判断（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/StringUtils.cpp # 字符串处理实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Conn.cpp # 时间基础接口实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/ComputeTime.cpp # 时间差计算实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Convert.cpp # 时间单位换算实现
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Detail.h # 时间模块内部工具（不安装）
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Year.cpp # 年
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Month.cpp # 月
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Day.cpp # 日
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Hour.cpp # 时
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Minute.cpp # 分
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Second.cpp # 秒
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Time/Millisecond.cpp # 毫秒
) # 源文件列表结束

add_library(Utils # 定义库目标 Utils：BUILD_SHARED_LIBS 与 vcpkg 都通过它识别库名与产物名
    ${UTILS_LIBRARY_TYPE} # 库类型：STATIC 或 SHARED（由上面的开关推导）
    ${UTILS_SOURCES} # 参与编译的源文件
    ${UTILS_PUBLIC_HEADERS} # 头文件不编译，仅让它们在 IDE 工程里显示出来
) # add_library 结束

add_library(jyoushitou::Utils ALIAS Utils) # 别名目标：使用方统一写 jyoushitou::Utils，与 find_package 导出的名字保持一致

include(GenerateExportHeader) # 引入模块：用它自动生成导出宏头文件，避免手写 __declspec

generate_export_header(Utils # 为目标 Utils 生成导出宏头文件
    BASE_NAME Utils # 影响默认宏名与文件名：生成 UtilsExport.h；导出条件宏仍是 Utils_EXPORTS（由 CMake 自动定义）
    EXPORT_MACRO_NAME Utils_API # 头文件里书写的修饰宏名：写在类/函数/变量前，如 Utils_API void init();
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/include/UtilsExport.h # 生成路径放在构建目录，避免与源码树 include/Utils.h 重名
    STATIC_DEFINE Utils_STATIC_DEFINE # 一旦定义此宏，Utils_API 展开为空：静态库场景不需要导入导出修饰
) # generate_export_header 结束

if(NOT BUILD_SHARED_LIBS) # 静态库时额外定义静态宏
    target_compile_definitions(Utils PUBLIC Utils_STATIC_DEFINE) # PUBLIC：使用方也必须看到该宏，否则会按 dllimport 解析而链接失败
endif() # 静态宏结束

target_include_directories(Utils # 设置目标 Utils 的头文件搜索路径
    PUBLIC # PUBLIC：既作用于库自身，也会传导给使用方
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> # 构建期：源码树里的公开头（ServiceID.h / Utils.h）
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include> # 构建期：生成的导出宏头 UtilsExport.h
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}> # 安装后：相对安装前缀的 include 目录，会被写进导出目标
) # 头文件路径结束

target_compile_features(Utils PUBLIC cxx_std_17) # 对外声明需要 C++17：PUBLIC 会传导给使用方，由编译器自动选择对应标准

target_compile_options(Utils PRIVATE # 编译选项：PRIVATE 只作用于库自身，不污染使用方
    "$<$<CXX_COMPILER_ID:MSVC>:/W4;/permissive-;/utf-8>" # MSVC：W4 严格告警 + permissive- 标准符合模式 + 源码按 UTF-8 读；多个选项必须整体加引号
    "$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Wpedantic>" # GCC / Clang：常用告警集，同样整体加引号
) # 编译选项结束

target_compile_definitions(Utils PRIVATE # 编译宏：PRIVATE 只作用于库自身
    "$<$<PLATFORM_ID:Windows>:NOMINMAX;WIN32_LEAN_AND_MEAN>" # Windows：禁止 min/max 宏（避免与 std::min/max 冲突）、精简 windows.h
    "$<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>" # MSVC：关闭 CRT 安全函数的弃用告警
    "$<$<CONFIG:Debug>:UTILS_DEBUG_BUILD>" # 调试构建标记：库内据此默认开 DEBUG 级别、逐行落盘；Release 下不定义
    UTILS_VERSION="${PROJECT_VERSION}" # 注入库版本号：供 init() 打印，避免在源码里硬编码版本
) # 编译宏结束

set_target_properties(Utils PROPERTIES # 设置目标的各类属性
    VERSION ${PROJECT_VERSION} # 动态库全版本：Linux 出 libUtils.so.1.1.0，Windows 写入 DLL 资源版本
    SOVERSION ${PROJECT_VERSION_MAJOR} # 动态库 soname 主版本：Linux 出 libUtils.so.1，主版本相同即二进制兼容
    DEBUG_POSTFIX "" # Debug 产物保持同名 Utils.lib / Utils.dll：vcpkg 等包管理器按「同名」打包两种配置，加 d 后缀会导致包校验失败；两者由各自库目录区分，不会混淆
    POSITION_INDEPENDENT_CODE ON # 位置无关代码：静态库也带 -fPIC，方便被其它动态库引用
    CXX_VISIBILITY_PRESET hidden # 非 Windows：默认隐藏符号，只导出标了 Utils_API 的（因此公开接口必须标注导出宏）
    VISIBILITY_INLINES_HIDDEN ON # 连带隐藏内联函数符号，减小动态符号表体积
) # 目标属性结束


# -----------------------------------------------------------------------------
# 3. 依赖
# -----------------------------------------------------------------------------
find_package(Threads REQUIRED) # 查找系统线程库：库内部用到 std::thread / std::mutex / std::condition_variable

target_link_libraries(Utils PUBLIC Threads::Threads) # 链接线程库：PUBLIC 让使用方也链接（公开头文件里出现了 std::atomic 等类型，必须传递）
# 提醒：凡是以 PUBLIC / INTERFACE 方式链接的依赖，都必须在 cmake/jyoushitou-utils-config.cmake.in 里 find_dependency 一次，
#       否则使用方 find_package(jyoushitou-utils) 时会因找不到 Threads::Threads 而报「目标不存在」。


# -----------------------------------------------------------------------------
# 4. 安装：库本体 / 头文件 / 包配置
# -----------------------------------------------------------------------------
include(CMakePackageConfigHelpers) # 引入模块：提供 configure_package_config_file 与 write_basic_package_version_file

install(TARGETS Utils # 安装目标 Utils
    EXPORT UtilsTargets # 归入导出集合 UtilsTargets：下面的 install(EXPORT) 会据此生成导入目标
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} # 静态库 .lib / .a 的安装目录
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} # 动态库 .so / .dylib 的安装目录
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} # Windows 的 .dll 属于 RUNTIME，必须写，否则 DLL 不会被安装
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} # 把 include 目录写进导出目标的 INTERFACE_INCLUDE_DIRECTORIES
) # 安装库本体结束

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ # 安装公开头文件：源码树 include/ 目录
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} # 安装到包内 include 目录，保持子目录结构
    FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp" # 只安装 .h / .hpp，过滤掉其它杂物
) # 安装公开头结束

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/UtilsExport.h # 单独安装生成的导出宏头：它在构建目录里，不是源码文件，必须显式安装
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} # 与公开头文件同目录，保证 #include "UtilsExport.h" 能找到
) # 安装导出宏头结束

# 构建时把公开头文件复制到库产物同级的 include 目录，便于免安装直接使用构建树
set(UTILS_HEADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/include) # 头文件输出目录：与库产物同级（就是 build/include）
add_custom_command(TARGET Utils POST_BUILD # 库构建完成后执行，实现「构建的同时」就把头文件备齐
    COMMAND ${CMAKE_COMMAND} -E make_directory ${UTILS_HEADER_OUTPUT_DIR} # 目录不存在则先创建
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/include ${UTILS_HEADER_OUTPUT_DIR} # 复制源码树里的全部公开头（含子目录）
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_BINARY_DIR}/include/UtilsExport.h ${UTILS_HEADER_OUTPUT_DIR}/UtilsExport.h # 再补上生成的导出宏头
    COMMENT "复制公开头文件到 ${UTILS_HEADER_OUTPUT_DIR}" # 构建日志里显示的提示文字
) # 自定义命令结束

install(EXPORT UtilsTargets # 导出目标集合：生成 jyoushitou-utils-targets.cmake
    FILE jyoushitou-utils-targets.cmake # 生成的目标描述文件名
    NAMESPACE jyoushitou:: # 导入目标前缀：使用方写 jyoushitou::Utils
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${UTILS_PACKAGE_NAME} # 存放位置：lib/cmake/jyoushitou-utils
) # 导出目标结束

configure_package_config_file( # 生成包配置文件 jyoushitou-utils-config.cmake
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/${UTILS_PACKAGE_NAME}-config.cmake.in # 模板文件
    ${CMAKE_CURRENT_BINARY_DIR}/${UTILS_PACKAGE_NAME}-config.cmake # 生成到构建目录
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${UTILS_PACKAGE_NAME} # 安装位置：用于计算配置里的相对路径（PACKAGE_PREFIX_DIR）
) # 生成包配置结束

write_basic_package_version_file( # 生成包版本文件 jyoushitou-utils-config-version.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/${UTILS_PACKAGE_NAME}-config-version.cmake # 生成到构建目录
    VERSION ${PROJECT_VERSION} # 版本号：使用方 find_package(jyoushitou-utils 1.2) 时据此判断
    COMPATIBILITY SameMajorVersion # 兼容策略：主版本相同即视为兼容
) # 生成包版本结束

install(FILES # 安装上面生成的两个包配置文件
    ${CMAKE_CURRENT_BINARY_DIR}/${UTILS_PACKAGE_NAME}-config.cmake # 包配置：使用方 find_package 会读它
    ${CMAKE_CURRENT_BINARY_DIR}/${UTILS_PACKAGE_NAME}-config-version.cmake # 包版本：配合版本兼容判断
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${UTILS_PACKAGE_NAME} # 与导出目标同目录，保证一次 find_package 全部加载
) # 安装包配置结束

install(FILES # 安装文档：把仓库根目录的 README.md / LICENSE 一并安装，随包分发
    ${CMAKE_CURRENT_SOURCE_DIR}/README.md # 项目说明文档
    ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE # 开源许可证（vcpkg 打包时也会用到）
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/Utils # 安装到 share/doc/Utils（DATAROOTDIR 即 share）
) # 安装文档结束

# 可选：同时导出「构建树」，让别的工程在未安装时也能 find_package(jyoushitou-utils)
# （把本工程的构建目录加进 CMAKE_PREFIX_PATH 即可，常用于同仓库多工程联调）
# export(EXPORT UtilsTargets FILE ${CMAKE_CURRENT_BINARY_DIR}/jyoushitou-utils-targets.cmake NAMESPACE jyoushitou::)


# -----------------------------------------------------------------------------
# 5. 可选目标：示例
# -----------------------------------------------------------------------------
option(Utils_BUILD_EXAMPLES "构建 Utils 示例程序" ${LIB_IS_TOP_LEVEL}) # 顶层构建时默认开启；被 add_subdirectory 引入时默认关闭

if(Utils_BUILD_EXAMPLES) # 示例开关
    add_subdirectory(examples) # 示例工程：demo.cpp + service.txt
endif() # 示例开关结束
