# Utils

通用的 C++ 工具库，提供 **I/O 输出、文件读写、时间处理与程序优雅退出** 等基础设施，供上位项目直接复用。

## 特性

- **统一输出**：控制台信息 / 错误 / 网络输出走同一套接口；带毫秒时间戳、服务名、级别、线程号
- **日志并发安全**：读写锁保证多线程下整行原子输出，不会互相穿插；写日志独占、查询共享
- **低开销**：级别先过滤再格式化、日志文件常开、按批落盘（ERROR 立即落盘），实测约 90 万行/秒
- **调试/发布两套策略**：Debug 构建默认 DEBUG 级别、逐行落盘、`UTILS_DEBUG_LOG` 带文件行号；Release 自动收敛为零开销
- **文件与日志**：追加、覆写写文件，日志目录自动检查与创建
- **时间工具**：当前时间戳、时间差计算、格式化时间与日期字符串、带毫秒并可按截断/向上/向下取整的时间
- **优雅退出**：跨平台（Windows 控制台事件 / POSIX 信号）统一退出流程，支持注册停止回调
- **服务寻址**：`ServiceID.h` 的 `Utils::ServiceID` 命名空间统一提供服务ID枚举、名称转换与 `service.txt` 配置读取；**编号支持从文件读取，不在代码里写死**
- **构建友好**：CMake 一键切换静态库 / 动态库，自动生成导出宏头文件，支持 `install` + `find_package`
- **开箱即用**：构建的同时自动把「公开头文件 + 生成的导出宏头」复制到库产物同级 `include/`，免安装即可直接引用

## 版本号规则

格式 `v主版本.功能版本.修复版本`，当前 **v3.0.2**：

| 改动类型     | 版本变化              | 例子            |
| ------------ | --------------------- | --------------- |
| 新增功能     | 第二位 +1             | v1.1.0 → v1.2.0 |
| 修复 bug     | 第三位 +1             | v1.2.0 → v1.2.1 |
| 不兼容的大改 | 第一位 +1（人工判断） | v1.x.x → v2.0.0 |

发版时三处必须同步，否则「库自述版本 / vcpkg 包版本 / 标签」会不一致：

1. `CMakeLists.txt` 的 `project(Utils VERSION x.y.z)` —— 决定库内 `Utils version x.y.z`
2. `ports/jyoushitou-utils/vcpkg.json` 的 `"version"` —— 决定 vcpkg 包版本
3. 提交后打标签 `git tag vx.y.z` —— 其它机器 vcpkg 从标签拉源码

## 目录结构

```
Utils/
├─ CMakeLists.txt              # 构建脚本
├─ include/                    # 公开头文件（会被安装）
│  ├─ Exit.h                   # 优雅退出：停止回调注册、控制台事件/信号、等待退出
│  ├─ File.h                   # 文件模块总入口（Output / Input / Json）
│  ├─ File/                    # 文件子模块
│  │  ├─ Dir.h                 # 目录工具：检查/确保存在/严格创建/可执行目录
│  │  ├─ Query.h               # 文件查询：存在性/普通文件/文件大小
│  │  ├─ Find.h                # 文件查找：findFile
│  │  ├─ Output/               # 输出相关
│  │  │  └─ Out.h              # 文件输出：outFileAdd / outFileWirte
│  │  ├─ Input/                # 输入相关
│  │  │  ├─ Stream.h           # 行游标：LineCursor（自动缓冲/强制缓冲/强制流式）
│  │  │  ├─ Input.h            # 文件读取总入口：readFile + Line/Cursor
│  │  │  ├─ Line.h             # readAllLines / readLine / isCommentLine
│  │  │  └─ Cursor.h           # readLines（游标）
│  │  └─ Json.h                # JSON 读写：JsonValue / parse / stringify
│  ├─ Out.h                    # 输出模块总入口（包含下面几组）
│  ├─ Out/                     # 输出子模块
│  │  ├─ Conn.h                # 控制台连接/日志级别/控制台开关/落盘
│  │  ├─ Color.h               # 控制台输出颜色：ConsoleColor / 按日志级别配色
│  │  ├─ Debug/                # 调试输出
│  │  │  ├─ Debug.h            # 调试输出：outDebug / outDebugAt
│  │  │  └─ Warn.h             # Debug 级警告：outWarn / outWarnAt
│  │  ├─ Release.h             # 普通输出：outMsg / outWarn / outErr / outNetMsg
│  │  └─ Log/                  # 日志文件与字段开关
│  │     ├─ LogLevel.h         # 日志级别枚举（Utils::LogLevel）
│  │     ├─ Field.h            # 日志字段开关：LogField / setLogFields
│  │     └─ Log.h              # 日志文件输出：outLog / flushLog / appendLogLine / flushOnCrash
│  ├─ ServiceID.h              # 服务ID总入口：聚合 ServiceID/Id.h 与 ServiceID/Config.h
│  ├─ ServiceID/               # 服务ID子模块
│  │  ├─ Id.h                  # 编号枚举、名称转换、当前服务编号
│  │  └─ Config.h              # 服务配置结构与 service.txt/JSON 读取
│  ├─ ReturnCode.h             # 服务业务返回码枚举（Utils::ReturnCode）
│  ├─ StringUtils.h            # 字符串工具：TrimCopy / NormalizeKey / Unquote / StripBom / EqualsIgnoreCase / ParseIntStrict / DetectIntegerRadix / split
│  ├─ Time/                    # 时间子模块
│  │  ├─ TimeUtils.h           # 时间模块总入口
│  │  ├─ Conn.h                # 时间基础接口：时间戳、时间差、完整时间/日期、本地时间转换、TimeRoundMode
│  │  ├─ ComputeTime.h         # 时间差计算：时间戳 / 时间字符串
│  │  ├─ Convert.h             # 时间单位换算：毫秒/秒/分/时/天/周
│  │  ├─ Year.h                # 年：getNowYear
│  │  ├─ Month.h               # 月：getNowMonth
│  │  ├─ Day.h                 # 日：getNowDayOfMonth
│  │  ├─ Hour.h                # 时：getNowHour
│  │  ├─ Minute.h              # 分：getNowMinute
│  │  ├─ Second.h              # 秒：getNowSecond
│  │  └─ Millisecond.h         # 毫秒：getNowMillisecond
│  └─ Utils.h                  # 总入口：聚合各子模块 + debugBuild / buildMode / init
├─ source/                     # 实现（不安装）
│  ├─ Exit.cpp                 # 优雅退出实现（含停止回调列表）
│  ├─ File/                    # 文件模块实现
│  │  ├─ Dir.cpp               # 目录工具实现
│  │  ├─ Query.cpp             # 文件查询实现
│  │  ├─ Find.cpp              # 文件查找
│  │  ├─ Detail.cpp            # 文件系统错误码映射
│  │  ├─ Detail.h              # 文件模块内部接口（不安装）
│  │  ├─ Output/               # 输出相关实现
│  │  │  └─ Out.cpp            # 文件输出
│  │  ├─ Input/                # 输入相关实现
│  │  │  ├─ Stream.cpp         # 行游标实现（自动/强制缓冲/流式）
│  │  │  ├─ Input.cpp          # readFile
│  │  │  ├─ Line.cpp           # readAllLines / readLine / isCommentLine
│  │  │  ├─ Cursor.cpp         # readLines（游标）
│  │  │  ├─ Internal.cpp       # 读取内部工具
│  │  │  └─ Internal.h         # 内部接口（不安装）
│  │  └─ Json.cpp              # JSON 解析与序列化
│  ├─ Out/                     # 输出模块实现
│  │  ├─ Conn.cpp              # 日志引擎、级别/控制台开关、落盘
│  │  ├─ Color.cpp             # 控制台输出颜色实现
│  │  ├─ Debug/                # 调试输出实现
│  │  │  ├─ Debug.cpp          # 调试输出
│  │  │  └─ Warn.cpp           # Debug 级警告输出
│  │  ├─ Release.cpp           # 普通输出
│  │  ├─ OutInternal.h         # 输出模块内部接口（不安装）
│  │  └─ Log/                  # 日志文件与字段开关实现
│  │     ├─ Field.cpp          # 日志字段开关实现
│  │     ├─ LogDetail.cpp      # 日志文件内部实现（状态/缓冲/文件切换）
│  │     ├─ LogDetail.h        # 日志文件内部接口（不安装）
│  │     ├─ LogFormat.cpp      # 日志行拼接实现
│  │     ├─ LogFormat.h        # 日志行拼接内部接口（不安装）
│  │     └─ Log.cpp            # 日志文件输出实现
│  ├─ ServiceID/               # 服务ID模块实现
│  │  ├─ Id.cpp                # 编号枚举、名称转换、当前服务编号
│  │  ├─ Config.cpp            # 服务配置读取与解析
│  │  ├─ Apply.cpp             # 配置应用：键值、裸值、文本行、JSON
│  │  ├─ Apply.h               # 配置应用逻辑（内部接口，不安装）
│  │  ├─ Parse.cpp             # 配置解析：注释剥离、内容解析、行解析
│  │  ├─ Parse.h               # 配置解析逻辑（内部接口，不安装）
│  │  ├─ Load.cpp              # 配置文件读取：文本 / JSON
│  │  ├─ Load.h                # 配置文件读取（内部接口，不安装）
│  │  ├─ ConfigInternal.h      # Finalize / Commit 内部接口（不安装）
│  │  ├─ Key.cpp               # 配置键名别名判断
│  │  └─ Key.h                 # 配置键名别名判断（内部接口，不安装）
│  ├─ StringUtils.cpp          # 字符串工具实现
│  ├─ Time/
│  │  ├─ Conn.cpp              # 时间基础接口实现
│  │  ├─ ComputeTime.cpp       # 时间差计算实现
│  │  ├─ Convert.cpp           # 时间单位换算实现
│  │  ├─ Detail.h              # 时间模块内部工具（不安装）
│  │  ├─ Year.cpp              # 年
│  │  ├─ Month.cpp             # 月
│  │  ├─ Day.cpp               # 日
│  │  ├─ Hour.cpp              # 时
│  │  ├─ Minute.cpp            # 分
│  │  ├─ Second.cpp            # 秒
│  │  └─ Millisecond.cpp       # 毫秒
│  └─ Utils.cpp                # 初始化、构建模式查询
├─ examples/                   # 示例程序（UtilsDemo）
│  ├─ CMakeLists.txt
│  ├─ demo.cpp                 # 服务配置/分级日志/并发日志/字符串工具/优雅退出
│  └─ service.txt              # 示例服务编号配置（构建时复制到 exe 旁）
├─ service.txt                # 微服务编号配置示例（放到 exe 旁边即可生效）
├─ ports/                      # vcpkg 端口（上位工程 find_package 用）
│  └─ jyoushitou-utils/
│     ├─ vcpkg.json            # 端口清单：包名 jyoushitou-utils、版本、依赖
│     ├─ portfile.cmake        # 构建脚本：本地开发用工作区源码，发布用 GitHub 标签
│     ├─ usage                 # 安装后打印的使用说明
│     └─ LICENSE               # 随包安装的许可证
└─ cmake/
   └─ jyoushitou-utils-config.cmake.in     # 包配置模板，供 find_package 使用
```

## 环境要求

- C++17 及以上
- CMake 3.16 及以上
- 支持 MSVC / GCC / Clang

## 构建

```shell
# 配置（默认构建静态库）
cmake -S . -B build

# 构建动态库：追加 -DBUILD_SHARED_LIBS=ON
cmake -S . -B build -DBUILD_SHARED_LIBS=ON

# 编译（VS 等多配置生成器需指定 --config）
cmake --build build --config Release
```

默认顶层构建会同时编译 `examples/UtilsDemo`；只要库本体时追加
`-DUtils_BUILD_EXAMPLES=OFF`。

### 构建 64 位（x64）版本

目标平台架构由 **CMake 生成器与工具链** 决定，`CMakeLists.txt` 本身无需改动，配置阶段选对平台即可。

**Visual Studio 生成器（默认 Win32，必须显式指定 x64）**

```powershell
cmake -S . -B build-x64 -G "Visual Studio 17 2022" -A x64
cmake --build build-x64 --config Release
```

- `-G` 请按本机安装的 VS 版本替换（如 `Visual Studio 16 2019`）；不写 `-A x64` 默认生成 Win32(x86)。
- 动态库再追加 `-DBUILD_SHARED_LIBS=ON`。
- 切换架构请使用**新的构建目录**（如 `build-x64`），不要复用旧的 `build`，否则会因生成器 / 平台不匹配报错。

**Ninja 生成器（需在 x64 开发者环境执行）**

```powershell
# 在 “x64 Native Tools Command Prompt for VS” 中执行
cmake -S . -B build-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-x64
```

确保进入的是 `vcvars64.bat`（x64）而非 `vcvars32.bat`（x86）。

**MinGW-w64**

```powershell
cmake -S . -B build-x64 -G "MinGW Makefiles" `
  -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc `
  -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-x64
```

**验证产物位数**

```powershell
dumpbin /headers build-x64\Release\Utils.lib | findstr machine
# 显示 machine (x64) 即为 64 位；(x86) 则是 32 位
```

> 多配置生成器（VS）务必带 `--config`（如 `--config Release`），否则默认走 Debug，产物位于 `build-x64\Debug\`。

主要产物（Windows + VS 生成器）：

| 产物             | 路径                                                                                                                                                                                                                                                                                                             |
| ---------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 静态库           | `build/Release/Utils.lib`                                                                                                                                                                                                                                                                                        |
| 动态库           | `build/Release/Utils.dll` + `Utils.lib`                                                                                                                                                                                                                                                                          |
| 生成的导出宏头   | `build/include/UtilsExport.h`                                                                                                                                                                                                                                                                                    |
| 复制的公开头文件 | `build/include/Exit.h`、`File.h`（含 `File/Dir.h`、`File/Query.h`、`File/Output/Out.h`、`File/Find.h`、`File/Input/Stream.h`、`File/Input/Input.h`、`File/Json.h`）、`Out.h`（含 `Out/Conn.h`、`Out/Color.h`、`Out/Debug/Debug.h`、`Out/Debug/Warn.h`、`Out/Log/Log.h`、`Out/Log/Field.h`、`Out/Log/LogLevel.h`、`Out/Release.h`）、`ServiceID.h`（含 `ServiceID/Id.h`、`ServiceID/Config.h`）、`ReturnCode.h`、`StringUtils.h`、`Time/TimeUtils.h`（含 `Time/Conn.h`、`Time/ComputeTime.h`、`Time/Convert.h`、`Time/Year.h`、`Time/Month.h`、`Time/Day.h`、`Time/Hour.h`、`Time/Minute.h`、`Time/Second.h`、`Time/Millisecond.h`）、`Utils.h`（构建时自动） |

> 构建完成后，`build/include/` 下即为「公开头文件 + 生成的 `UtilsExport.h`」一整套头，可直接连同库文件使用。

## 安装与使用

```shell
cmake --install build --prefix out --config Release
```

在上位工程中通过包配置引入：

```cmake
find_package(jyoushitou-utils CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE jyoushitou::Utils)
```

同仓库联调也可直接源码引入：

```cmake
add_subdirectory(path/to/Utils)
target_link_libraries(your_app PRIVATE jyoushitou::Utils)
```

## 通过 vcpkg 使用（推荐给上位工程）

本仓库内置了 vcpkg 端口（`ports/jyoushitou-utils/`），装好之后**上位工程不需要再关心头文件路径和
`.lib` 路径，只写包名即可**：

```cmake
find_package(jyoushitou-utils CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE jyoushitou::Utils)
```

端口会按三元组自动选择链接方式，并自动带出 `Threads::Threads`、C++17 要求以及静态库所需
的 `Utils_STATIC_DEFINE` 宏——这正是它比「手动把 `Utils.lib` 拖进工程」更省事的地方，
Debug / Release 也不会再出现 ABI 混用。

### 1. 安装本包

```powershell
# 开发方式（端口就在源码仓库里）：直接拿当前工作区当源码，改完重装即生效，免 push 免联网
& $env:VCPKG_ROOT\vcpkg.exe install jyoushitou-utils `
    --overlay-ports=D:\WebService_Project\Common_CPP\Utils\ports `
    --triplet x64-windows `
    --editable

# 正式方式：端口被单独发布成注册表后，从 GitHub 的 v3.0.2 标签构建
# （需先打好 v3.0.2 标签，并把下载到的 SHA512 填进 portfile.cmake）
& $env:VCPKG_ROOT\vcpkg.exe install jyoushitou-utils --triplet x64-windows
```

- `--triplet x64-windows` 得到动态库，`--triplet x64-windows-static` 得到静态库。
- 本地源码改动后需强制重装：先 `vcpkg remove jyoushitou-utils:<triplet>`，再执行上面的 `install`（`--editable` 跳过二进制缓存重新编译）。
- `ports/jyoushitou-utils/portfile.cmake` 会自动判断：端口位于源码仓库内就用工作区源码，否则从
  GitHub 标签下载并校验 SHA512。
- 首次联网构建若报 SHA512 不匹配，vcpkg 会直接打印真实哈希值，复制进 portfile 即可。

### 2. 上位工程引用

上位工程用 `--overlay-ports`（或写进 `vcpkg-configuration.json`）指向本仓库的 `ports`
目录，然后在自己的 `CMakeLists.txt` 里 `find_package(jyoushitou-utils CONFIG REQUIRED)` 即可。

在 `CMakeLists.txt` 顶部指定 vcpkg 工具链（已有则忽略）：

```cmake
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND DEFINED ENV{VCPKG_ROOT})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "vcpkg toolchain")
endif()
```

配置时把三元组与 overlay 端口一起传进去：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_OVERLAY_PORTS="D:/WebService_Project/Common_CPP/Utils/ports" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
```

> 用 `x64-windows-static`（静态 CRT）时，上位工程需同时声明 `CMAKE_MSVC_RUNTIME_LIBRARY`
> 为 `MultiThreaded$<$<CONFIG:Debug>:Debug>`，否则会出现 `RuntimeLibrary` 不匹配的链接错误；
> 用默认的 `x64-windows`（动态 CRT）则无需任何额外设置。

### 3. 怎么在 vcpkg 里“找”这个包

`jyoushitou-utils` 不在 [vcpkg 官方端口库](https://github.com/microsoft/vcpkg/tree/master/ports) 里，
所以 `vcpkg search jyoushitou-utils` 找不到它——它是**本仓库自带的端口（overlay port）**。查找方式是
带上 `--overlay-ports` 让 vcpkg 去看本仓库：

```powershell
# 在官方端口库 + 本仓库端口里搜索（加 --overlay-ports 才会出现 jyoushitou-utils）
& $env:VCPKG_ROOT\vcpkg.exe search jyoushitou-utils --overlay-ports=D:\WebService_Project\Common_CPP\Utils\ports

# 看本机装了哪些版本（x64-windows / x64-windows-static 各一行）
& $env:VCPKG_ROOT\vcpkg.exe list jyoushitou-utils

# 看完整描述（list 默认截断长文本）
& $env:VCPKG_ROOT\vcpkg.exe list jyoushitou-utils --x-full-desc

# 机器可读的 JSON 输出（版本号、ABI、状态一目了然）
& $env:VCPKG_ROOT\vcpkg.exe list jyoushitou-utils --x-json
```

“找”的完整链条是：**ports 目录（端口位置）→ 端口名 `jyoushitou-utils`（安装写这个）→
`find_package(jyoushitou-utils)`（CMake 写这个）→ 链接 `jyoushitou::Utils`**。上位工程只要记住后两个。

### 4. 日常更新：改了 Utils 代码后怎么让 vcpkg 里的包也更新

> 核心要点：vcpkg 判断“要不要重建”只看 **版本号 + ABI 哈希**，而 overlay 端口的源码是
> 你本地工作区，**改代码不会改变这两者**——所以直接重装、加 `--recurse`、加
> `--no-binarycaching` 单独用都不行，vcpkg 会认为“已安装/缓存里有”，直接跳过。

正确的更新三步（实测有效）：

```powershell
# 1) 先在源码仓库里构建，确认改动本身没问题
cmake --build build\build-x64 --config Release

# 2) 卸载旧包（关键一步：让 vcpkg 忘掉“已安装”这个状态）
& $env:VCPKG_ROOT\vcpkg.exe remove jyoushitou-utils --triplet x64-windows

# 3) 重新安装（必须带 --no-binarycaching，否则会从二进制缓存里恢复旧包）
& $env:VCPKG_ROOT\vcpkg.exe install jyoushitou-utils --no-binarycaching `
    --overlay-ports=D:\WebService_Project\Common_CPP\Utils\ports --triplet x64-windows
```

第 3 步若省略 `--no-binarycaching`，日志会显示 `Restored 1 package(s) from ...archives`，
装回去的是**旧代码**——这是最容易踩的坑。静态库版本同理，把三元组换成
`x64-windows-static` 再走一遍 2、3 步。

**怎么确认真的更新了**：库里 `Utils::init()` 会打印版本号，上位工程运行时第一行就是它；
也可以在包里搜字符串确认：

```powershell
Select-String -Path "$env:VCPKG_ROOT\installed\x64-windows\bin\Utils.dll" -Pattern 'Utils version' -Encoding ascii
```

上位工程侧只需重新构建即可，CMake 不用重新配置（头文件与库路径没变）：

```powershell
cmake --build build --config Release
```

**改了版本号时**（比如发布 1.2.0）：同步改 `ports/jyoushitou-utils/vcpkg.json` 的 `version`，并在
仓库打上 `v1.2.0` 标签，其它机器的 vcpkg 才会去拉新源码；只改 `port-version`
（`1.2.0#1` 的 `#1`）表示“上游源码没变、只是端口脚本改了”，不会重新下载源码。

### 5. 包名与用法速查

| 项目         | 值                                                                                                                                                                                                   |
| ------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 端口名       | `jyoushitou-utils`                                                                                                                                                                                   |
| CMake 查找名 | `find_package(jyoushitou-utils CONFIG REQUIRED)`                                                                                                                                                     |
| 链接目标     | `jyoushitou::Utils`                                                                                                                                                                                  |
| 头文件       | `#include "Utils.h"`（自动带出 `Exit.h`、`File.h`（含 Conn/Out/Find/Stream/Input）、`Out.h`（含 Conn/Debug/Log/Release）、`ServiceID.h`、`StringUtils.h`、`Time/TimeUtils.h`、`UtilsExport.h`） |
| 端口位置     | `ports/jyoushitou-utils/`                                                                                                                                                                            |
| 依赖         | 仅 `Threads`（系统线程库），无第三方依赖                                                                                                                                                             |
| 更新命令     | `remove` 后 `install --no-binarycaching`（见上一节）                                                                                                                                                 |

### 6. 为支持发包所做的改动（需要改动源码时请注意）

| 改动                                                                | 原因                                                                                                 |
| ------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------- |
| 公开头文件与含中文的源文件改为 **UTF-8 带 BOM**                     | 头文件含中文注释且无 BOM 时，MSVC 在 GBK 代码页下会解析错乱，甚至吞掉 `#include`，使用方一编译就报错 |
| 公开接口补上 `Utils_API` 导出宏（含 `Utils::ServiceID::serviceID`） | `CXX_VISIBILITY_PRESET hidden` + generate_export_header 的语义要求显式导出，否则动态库链接失败       |
| `DEBUG_POSTFIX` 置空，Debug / Release 产物同名                      | vcpkg 按「同名」打包两种配置，加 `d` 后缀会导致包校验失败；两者由各自目录区分，不会混淆              |
| `init()` 打印库版本号（`UTILS_VERSION` 宏）                         | 一眼确认上位工程链接到的到底是哪一版，排查“包没更新”时非常有用                                       |

## 微服务编号：从 service.txt 读取（不再写死）

每个微服务启动时，`Utils::init()` 会自动读取 `service.txt`，把编号写入全局 `Utils::ServiceID::serviceID`。
**同一份可执行文件，换一个 txt 就是另一个服务，不用重新编译。**

### 文件格式

```ini
# service.txt —— 下面几种写法都支持
id = 11                # 键值对：= 或 : 都行，键名大小写/下划线不限（service_id 也可）
name = User            # 服务名：日志里 [名称] 显示的就是它

# 也可以只写一行：
# 11                   # 只写数字 → 直接当编号
# User                 # 只写内置服务名 → 自动推出编号

# 枚举里没有的新微服务：编号和名字都可以在文件里自定义
# id = 101
# name = PaymentGateway
```

- 键名不区分大小写，且忽略空格、制表符、下划线、连字符（`Service_ID`、`service-id` 都等价于 `serviceid`）
- `id` 别名：`id`、`serviceid`、`servicenumber`、`number`、`num`、`code`、`servicecode`
- `name` 别名：`name`、`servicename`、`title`
- 注释用 `#`、`;`、`//` 或 `/* */`（支持跨行）；行尾注释要在 `#` 前留一个空格（`id = 11  # 用户服务`）
- 支持 UTF-8 BOM 与 CRLF，用记事本直接保存就能用
- 编号必须是合法整数：默认十进制，支持 `0x`/`0b`/`0o` 前缀或 `h`/`b`/`o` 后缀；写错时**保持原编号不变**，并记录失败原因
- `Id::Null = 0` 表示无效/未指定，不能写进配置；`Id::Test = 17` 是测试服务器实例编号
- 只写 `name` 且不是内置服务名时，会自动从内置最大值之后（`Test = 17` → `18`）分配编号；
  自动编号会跳过已占用的编号；同一进程内同名复用，跨进程唯一性仍需显式写 `id`
- 可选 `ip` / `port`：同时配置后服务名拼接为 `基础名@ip:port`（如 `User@192.168.1.10:8080`）；
  只配置其中一个会返回 `ConfigLoadFail`；端口范围 1-65535
- `ip` 别名：`ip`、`host`、`hostname`、`address`、`ipaddress`；`port` 别名：`port`、`serviceport`、`listenport`
- 同一内置服务可配置多个实例，共享内置枚举编号（如 `User` 都是 11），用实例名中的 `ip:port` 区分
- 非内置的显式 `id` 已被其他服务名占用时返回 `ConfigLoadFail`
- 配置里没有可识别的服务名时，`ServiceConfig::name` 使用 `UnknownServiceName`；
  裸值（无 key）无法识别时使用 `UnknownServiceName1`、`UnknownServiceName2`……依次递增

也支持 JSON 对象格式（可用于 `service.txt`，也可以显式指定 `.json` 文件）：

```json
{
  "id": 11,
  "name": "User"
}
```

- JSON 根节点必须是对象；`id` 可为数字或数字字符串，`name` 必须是字符串
- JSON 同样支持 `ip`、`port` 字段（`port` 可为数字或数字字符串）
- 键名别名与文本格式一致；出现未知键会解析失败
- 支持 UTF-8 BOM；JSON 语法错误返回 `ConfigLoadFail`

### 查找顺序

1. 当前工作目录 `service.txt`
2. 可执行文件所在目录 `service.txt`
3. 可执行文件目录 `config/service.txt`

也可以显式指定路径：

```cpp
Utils::ServiceID::loadServiceConfig("D:/deploy/User/service.txt");
```

> 在 `init()` 之前调用它指定过文件时，`init()` 不会再用默认的 `service.txt` 覆盖。

### 代码里怎么用

```cpp
Utils::init();                 // 自动加载 service.txt，日志里会打印来源与编号
Utils::Out::Release::outMsg("服务启动"); // 前缀直接是配置里的服务名：[User][INFO ]...

// 需要时读取当前配置（例如健康检查接口、启动自检）
Utils::ServiceID::ServiceConfig cfg = Utils::ServiceID::currentServiceConfig();
if (!cfg.fromFile)
{
    Utils::Out::Release::outErr("没读到配置：" + cfg.error);
}
```

`Utils::ServiceID::serviceName()` 的取值优先级：配置里的 `name` → 内置枚举名 → `ID:<编号>`。

> **2.0 起为破坏性变更**：不再有全局 `ServiceID` / `Message.h`。旧写法
> `Utils::serviceID = RPCGateway;` 需改成
> `Utils::ServiceID::serviceID = Utils::ServiceID::RPCGateway;`；
> 且代码里的手动赋值会覆盖配置读取的结果，想让 txt 生效就不要赋值。

## 日志输出（多线程安全 + 低开销）

### 格式

```
[2026-11-30 08:04:15.123][User][INFO ][tid:12345] 服务启动
```

时间段带毫秒、服务名（来自 `service.txt`，配置了 ip/port 时为 `实例名@ip:port`）、级别、线程号——
多线程压测时一眼能看出每条是谁写的。
`INFO`/`WARN`/`DEBUG` 走 stdout，`ERROR` 走 stderr。

### API

```cpp
Utils::Out::Debug::outDebug("调试细节，默认级别下会被直接丢弃");
Utils::Out::Debug::outWarn("仅 Debug 级别输出的警告（黄色 WARN）"); // Info 级别返回 Inactive
Utils::Out::Release::outMsg("普通信息");
Utils::Out::Release::outWarn("警告");
Utils::Out::Release::outErr("错误");                        // 立即落盘，崩溃也不丢最后一条
Utils::Out::Conn::setLogLevel(Utils::LogLevel::Warn);     // 低于 Warn 的日志连格式化都不做
Utils::Out::Conn::setConsoleEnabled(false);               // 只写文件，不刷终端（吞吐更高）
Utils::Out::Conn::setConsoleEnabled(true);
Utils::Out::Conn::flush();                                // 等价于 Utils::Out::Log::flushLog()
Utils::Out::Log::flushLog();                                    // 需要「写完立刻可见」时手动落盘
std::string logFile = Utils::Out::Log::currentLogFile(); // logs/2026-11-30-logs.txt
```

`Utils::Out::Log::outLog(msg)` 仍是「原样追加一行」（不加时间戳/前缀），需要带格式的日志用 `Out::Release::out*`。

### 日志字段开关

默认打印全部字段（`LogField::All`），上层项目可按需隐藏或恢复：

```cpp
using Utils::Out::Conn::LogField;

Utils::Out::Conn::setLogFieldEnabled(LogField::Time, false);   // 隐藏时间
Utils::Out::Conn::setLogFieldEnabled(LogField::Thread, false); // 隐藏线程号

Utils::Out::Conn::setLogFields(LogField::Service | LogField::Level | LogField::Message);
Utils::Out::Conn::setLogFields(LogField::All);                 // 恢复默认

if (Utils::Out::Conn::logFieldEnabled(LogField::Time))
{
    // 当前时间字段是否开启
}
```

可用字段：`Time`、`Service`、`Level`、`Thread`、`Message`，以及组合 `All` / `None`。
`Message` 关闭时只输出前缀；`None` 时输出空行。字段开关是原子的，可在运行期间随时调整。

### 异步输出队列

默认开启 FIFO 输出队列：日志组装完成后入队，由单个后台线程按入队顺序写控制台和日志文件。
调用线程只承担格式化与入队，不再等待终端或文件 IO，适合瞬间超高并发日志。

```cpp
Utils::Out::Conn::logQueueEnabled();          // 默认 true
Utils::Out::Conn::setLogQueueEnabled(false);  // 同步等待：每条日志处理完才返回
Utils::Out::Conn::setLogQueueEnabled(true);   // 恢复异步
Utils::Out::Conn::flush();                    // 等待队列排空并把日志文件刷盘
```

- `Out::Release::out*` 与 `Out::Log::outLog` 共用同一个队列，保证相互之间的调用顺序
- `flush()` / `Out::Log::flushLog()` 会等待队列排空后再刷新文件缓冲
- `gracefulShutdown()` 会先 flush 再关闭日志文件
- `flushOnCrash()` 只做文件缓冲尽力落盘，不等待队列排空
- 队列当前不设容量上限；极端写入速度持续高于消费速度时内存会增长

### 并发与性能设计

| 做法                                                 | 解决什么                                                        |
| ---------------------------------------------------- | --------------------------------------------------------------- |
| 写日志取 `std::shared_mutex` 独占锁，整行一次性写出  | 多线程同时打日志不会互相穿插成「糊在一团」                      |
| 查询路径/落盘等只读操作取共享锁                      | 查日志路径不阻塞其它查询                                        |
| 级别判断在加锁和格式化之前（原子量）                 | 被过滤的日志零成本，不占锁、不拼字符串                          |
| 日志文件常开、目录只建一次                           | 消掉每条日志的 open/close、`create_directories` 系统调用        |
| 内存缓冲攒批：达到 64KB 或 128 行、遇到 ERROR 才写盘 | 一次 write 写多行，syscall 大幅减少；掉电最多丢一批，ERROR 不丢 |
| 控制台接终端才逐行 flush，重定向时保持缓冲           | 交互时即时可见，重定向/管道时不被 flush 拖慢                    |
| 时间戳/级别格式化在锁外完成                          | 临界区只做「写」这一件事，减少线程排队                          |

实测（本机 Release，关闭控制台）：**20000 行 22 ms，约 90 万行/秒**。
并发压测还验证过：8 线程写 4000 行，逐行校验格式与条数（无截断、无重复、无丢失），并在写入的同时开 4 个线程读服务名/配置验证读写锁不死锁。

> 日志按天分文件：`logs/YYYY-M-D-logs.txt`；`Utils::Out::Log::setLogsDir("dir")` 可改目录。
> Release 下写文件前先把日志攒进内存缓冲区（`Utils::Out::Log::setLogsBufferLength(64)`，默认 64KB；
> 设为 `0` 表示每行直接写），缓冲满/满 128 行/ERROR/`flushLog()`/退出时整批落盘。
> Debug 构建默认**不进缓冲区**：每行直写并 flush，保证崩溃/断点前最后一行一定在文件里。
> `Utils::Exit::gracefulShutdown()` 退出前会自动 flush 并关闭日志文件。
> 异常终止兜底：`Utils::init()` 会安装 terminate / abort / 未处理 SEH / 致命信号处理，
> 崩溃前尽力把内存缓冲与文件缓冲刷出；若崩溃时正持有日志锁则跳过（避免死锁）。
> 只保证进程异常终止前落盘，不保证断电。

### 调试构建 vs 正式发布

同一份代码，按构建配置自动切换打印策略，不需要改业务代码：

| 行为               | 调试构建（Debug）                                    | 正式发布（Release）                  |
| ------------------ | ---------------------------------------------------- | ------------------------------------ |
| 默认日志级别       | `DEBUG`：`outDebug` 直接输出                         | `INFO`：`DEBUG` 被丢弃               |
| 控制台刷新         | 每行立即刷新（重定向到文件也刷）                     | 仅接终端时逐行；重定向时缓冲         |
| 日志落盘           | 每行直写 + flush（不走缓冲区，崩溃也不丢）           | 每 64KB / 128 行一批 + ERROR 立即    |
| `UTILS_DEBUG_LOG`  | 输出，自动带 `文件:行号`                             | 编译为空语句，零开销                 |
| `UTILS_DEBUG_ONLY` | 执行                                                 | 编译为空语句                         |
| 启动自述           | `Utils version 3.0.2 (Debug build, log level=DEBUG)` | `...(Release build, log level=INFO)` |

```cpp
UTILS_DEBUG_LOG("连接已建立 fd=" + std::to_string(fd)); // 正式发布下这行连字符串都不会生成
UTILS_DEBUG_ONLY(assert(ptr != nullptr));               // 只在调试构建执行

if (Utils::debugBuild() == Utils::ReturnCode::Success)      // 库本体是否为调试构建
{
    // ...
}
const char* mode = Utils::buildMode(); // "Debug" / "Release"
```

构建模式的判定：CMake 的 Debug 配置会注入 `UTILS_DEBUG_BUILD`；MSVC 的 `_DEBUG`、
GCC/Clang 调试构建未定义 `NDEBUG` 也会被识别。运行期仍可用
`Out::Conn::setLogLevel()` / `Out::Conn::setConsoleEnabled()` 覆盖默认行为。

> 实测：Release 下 2 万条约 24 ms（约 83 万行/秒）；Debug 因为逐行落盘约 519 ms（仍远快于业务量）。

## 快速开始（示例）

下面是一个最小可用示例，涵盖初始化、输出、时间、日志与优雅退出：

```cpp
// demo.cpp
#include "Utils.h"   // 库总入口（会自动包含 Exit.h、File.h（含 Conn/Out/Find/Stream/Input/Json）、Out.h（含 Conn/Debug/Log/Release）、ServiceID.h、StringUtils.h、Time/TimeUtils.h 与 UtilsExport.h）

int main()
{
    // 1) 初始化：搭建控制台并注册退出相关处理，应在程序早期调用
    //    同时会从 service.txt 读取微服务编号，写入 Utils::ServiceID::serviceID
    Utils::init();

    // 2) 服务编号已由配置决定，不再写死
    //    确有需要才手动覆盖：
    //    Utils::ServiceID::serviceID = Utils::ServiceID::Test;

    // 3) 统一输出（信息 / 错误 / 网络）
    Utils::Out::Release::outMsg("服务启动");
    Utils::Out::Release::outErr("这是一条错误提示");
    Utils::Out::Release::outNetMsg(1001, "网络输出示例");   // 参数：消息ID + 内容

    // 4) 时间工具
time_t t0 = Utils::Time::nowTime();                          // 当前时间戳
Utils::Out::Release::outMsg("当前时间：" + Utils::Time::getNowtime()); // 格式化时间
Utils::Out::Release::outMsg("带毫秒：" +
    Utils::Time::getNowtimeMs(Utils::Time::TimeRoundMode::Ceil));      // Ceil/Floor/Truncate 可选
    Utils::Out::Release::outMsg("当前日期：" + Utils::Time::getNowDay()); // 格式化日期
    // ... 业务处理 ...
    Utils::Out::Release::outMsg("本次处理耗时(秒)：" + std::to_string(Utils::Time::computeTime(t0)));

    // 5) 文件与日志
    Utils::Out::Log::setLogsDir("logs");          // 自定义日志目录（默认即 "logs"）
    Utils::File::Dir::ensureDir("logs");         // 确保目录存在（已存在也算成功）
    Utils::File::Dir::createDir("logs2");        // 严格创建（已存在返回 AlreadyExists）
    Utils::Out::Log::outLog("写入一条日志");           // 写入日志文件
    Utils::File::Out::outFileAdd("data.txt", "追加一行\n"); // 追加写文件，返回 Utils::ReturnCode
    Utils::File::Out::outFileWirte("data.txt", "覆盖内容\n"); // 覆写文件，返回 Utils::ReturnCode
    std::string text;
    Utils::File::Input::readFile("data.txt", text);          // 读取整个文件，返回 Utils::ReturnCode
    const auto lines = Utils::File::Input::readLines("data.txt"); // 按行读取

    // 6) 优雅退出：注册停止回调，阻塞等待退出信号
    Utils::Exit::registerStopCallback([](){
        Utils::Out::Release::outMsg("收到退出信号，开始清理资源...");
    });

    // 主线程在此阻塞，直到收到系统退出信号或外部调用 recviceExit()
    Utils::Exit::waitExit();

    // 退出流程（waitExit 返回后触发，或手动调用）
    Utils::Exit::gracefulShutdown();
    return 0;
}
```

> 编译时请确保 `UtilsExport.h` 与 `Exit.h`、`File.h`（含 `File/` 子目录）、`Out.h`（含 `Out/` 子目录）、`ServiceID.h`、`StringUtils.h`、`Time/TimeUtils.h`、`Utils.h` 在同一包含目录（构建后位于 `build/include/`）。

- 完整示例见 examples/demo.cpp

## 示例程序（examples/）

仓库自带一个可运行的示例 `examples/demo.cpp`，覆盖：`service.txt` 配置读取、分级日志、
并发日志（读写锁保证整行不交错）、字符串工具、时间、日志文件、停止回调与优雅退出。

```powershell
cmake -S . -B build-x64 -G "Visual Studio 17 2022" -A x64 -DUtils_BUILD_EXAMPLES=ON
cmake --build build-x64 --config Release
.\build-x64\examples\Release\UtilsDemo.exe
```

- `examples/service.txt` 构建后会自动复制到 exe 同目录，`Utils::init()` 启动时读取
- 日志同时输出到控制台与 `logs/YYYY-M-D-logs.txt`
- 示例最后调用 `Utils::Exit::gracefulShutdown()`，可看到停止回调被触发

## 直接使用头文件 + 库文件

不使用 CMake 时，手动把「公开头文件 + 生成的导出宏头 + 库文件」组合起来即可。

### 需要的文件

| 类别       | 来源                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           |
| ---------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 公开头文件 | `include/Exit.h`、`include/File.h`、`include/File/Dir.h`、`include/File/Query.h`、`include/File/Output/Out.h`、`include/File/Find.h`、`include/File/Input/Stream.h`、`include/File/Json.h`、`include/File/Input/Input.h`、`include/File/Input/Line.h`、`include/File/Input/Cursor.h`、`include/Out/Log/Log.h`、`include/Out/Log/Field.h`、`include/Out/Log/LogLevel.h`、`include/Out.h`、`include/Out/Conn.h`、`include/Out/Color.h`、`include/Out/Debug/Debug.h`、`include/Out/Debug/Warn.h`、`include/Out/Release.h`、`include/ServiceID.h`、`include/ServiceID/Id.h`、`include/ServiceID/Config.h`、`include/ReturnCode.h`、`include/StringUtils.h`、`include/Time/TimeUtils.h`、`include/Time/Conn.h`、`include/Time/ComputeTime.h`、`include/Time/Convert.h`、`include/Time/Year.h`、`include/Time/Month.h`、`include/Time/Day.h`、`include/Time/Hour.h`、`include/Time/Minute.h`、`include/Time/Second.h`、`include/Time/Millisecond.h`、`include/Utils.h` |
| 导出宏头   | 构建目录 `build/include/UtilsExport.h`（或安装后的 `out/include/UtilsExport.h`）                                                                                                                                                                                                                                                                                                                                                                                                               |
| 库文件     | 静态库 `Utils.lib` / `libUtils.a`，或动态库 `Utils.dll` + `Utils.lib` / `libUtils.so`                                                                                                                                                                                                                                                                                                                                                                                                          |

> 注意：`UtilsExport.h` 由 `generate_export_header` 生成，不在源码树里，必须从构建/安装目录取。
> 头文件里 `#include "UtilsExport.h"`，因此二者要在同一包含目录中。
>
> 省事做法：构建完成后 `build/include/` 已经同时包含「公开头文件 + 生成的 `UtilsExport.h`」一整套，
> 直接把这个目录整体拷到你的工程即可（见上面「主要产物」表）。

### 推荐目录摆放

```
myapp/
├─ include/                # 直接把 build/include 整个目录拷贝过来即可
│  ├─ Exit.h
│  ├─ File.h
│  ├─ File/
│  │  ├─ Dir.h
│  │  ├─ Query.h
│  │  ├─ Find.h
│  │  ├─ Output/
│  │  │  └─ Out.h
│  │  ├─ Input/
│  │  │  ├─ Stream.h
│  │  │  ├─ Input.h
│  │  │  ├─ Line.h
│  │  │  └─ Cursor.h
│  │  └─ Json.h
│  ├─ Out.h
│  ├─ Out/
│  │  ├─ Conn.h
│  │  ├─ Color.h
│  │  ├─ Debug/
│  │  │  ├─ Debug.h
│  │  │  └─ Warn.h
│  │  ├─ Log/
│  │  │  ├─ Field.h
│  │  │  ├─ Log.h
│  │  │  └─ LogLevel.h
│  │  └─ Release.h
│  ├─ ServiceID.h
│  ├─ ServiceID/
│  │  ├─ Id.h
│  │  └─ Config.h
│  ├─ ReturnCode.h
│  ├─ StringUtils.h
│  ├─ Time/
│  │  └─ TimeUtils.h
│  ├─ Utils.h
│  └─ UtilsExport.h        # 构建时自动生成于 build/include
├─ lib/
│  └─ Utils.lib            # 静态库；动态库再从 build/Release 补 Utils.dll
└─ src/
   └─ main.cpp
```

### MSVC 命令行示例（静态库）

```bat
cl /std:c++17 /EHsc /I include src\main.cpp /link lib\Utils.lib
```

### GCC / Clang 命令行示例（静态库）

```shell
g++ -std=c++17 -I include src/main.cpp -L lib -lUtils -pthread -o myapp
```

### 动态库注意事项

- **Windows**：程序运行时需能找到 `Utils.dll`，把它放到 exe 同目录或加入 `PATH`。
- **Linux**：运行时需能找到 `libUtils.so`，可通过 `-Wl,-rpath` 指定路径，或设置 `LD_LIBRARY_PATH`。
- 动态库使用方**不要**定义 `Utils_STATIC_DEFINE`；链接静态库时才需要该宏（CMake 会自动处理，手动引用时按静态库默认即可）。

## 模块速览

| 模块     | 命名空间            | 说明                                                                                                                                                                                                                                  |
| -------- | ------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 服务标识 | `Utils::ServiceID`  | 服务编号与名称；类型名为 `Utils::ServiceID::Id`（避免与命名空间同名），枚举值如 `Utils::ServiceID::User`；提供 `ServiceName` / `ServiceIDFromName`（返回 `ReturnCode`）与 `service.txt` 读取（`loadServiceConfig` 返回 `ReturnCode`） |
| 退出     | `Utils::Exit`       | 优雅退出、停止回调注册、信号/控制台事件、退出等待                                                                                                                                                                                     |
| 返回码   | `Utils::ReturnCode` | 服务业务返回码枚举（`include/ReturnCode.h`）                                                                                                                                                                                          |
| 时间     | `Utils::Time`       | 时间戳、时间差、格式化时间 / 日期                                                                                                                                                                                                     |
| 退出     | `Utils::Exit`       | 优雅退出、停止回调注册、信号/控制台事件、退出等待                                                                                                                                                                                     |
| 文件     | `Utils::File`       | 文件模块：`File::Dir`（目录工具）、`File::Query`（文件查询/文件大小）、`File::Out`（输出）、`File::Find`（查找）、`File::Stream`（行游标：自动/强制缓冲/流式）、`File::Input`（读取）、`File::Json`（JSON 读写）；写读接口返回 `Utils::ReturnCode`                                   |
| 日志文件 | `Utils::Out::Log`   | `outLog` 原样追加、`flushLog` 手动落盘、`appendLogLine`（Out 引擎内部）、`flushOnCrash`（Exit 崩溃落盘）                                                                                                                              |
| 输出     | `Utils::Out`        | `Out::Release`（outMsg/outWarn/outErr/outNetMsg）、`Out::Debug`（outDebug/outDebugAt/outWarn/outWarnAt）、`Out::Conn`（级别/控制台开关/flush）                                                                                                          |
| 字符串   | `Utils::String`     | 字符串工具：`TrimCopy` / `NormalizeKey` / `Unquote` / `StripBom` / `EqualsIgnoreCase`（返回 `ReturnCode`）/ `ParseIntStrict`（返回 `ReturnCode`）/ `DetectIntegerRadix`（返回进制）/ `split`                                          |

## 许可证

本项目基于 [MIT License](LICENSE) 开源，版权所有 (c) 2026 ThornFireSky。
