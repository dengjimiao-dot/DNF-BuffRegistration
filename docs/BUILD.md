# 构建说明

## 环境

安装Visual Studio 2022或Build Tools 2022，并选择“使用C++的桌面开发”、MSVC v143 x86/x64和Windows SDK。只支持Windows/MSVC的Win32（x86）目标，项目使用C++17及静态CRT。无需Python、CMake、PVF、抓取文件或外部工程源码即可编译DLL。

## 命令行

在源码根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

强制重新编译：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 -Rebuild
```

脚本通过Visual Studio附带的vswhere定位MSBuild，不下载或安装依赖。构建失败时终止，不复制旧DLL冒充成功。它只在项目内部写入 `build/` 和 `Release/`，不会部署或启动游戏。

`Release/` 包含DLL、INI、XUI、使用说明、MIT许可证和SHA256SUMS.txt。发布时将该目录内容压缩为运行包；源码仓库不提交这两个生成目录。

## Visual Studio

打开根目录 `BuffRegistrationPlugin.sln`，选择 `Release | Win32` 后生成解决方案。DLL输出至 `build/Win32/Release/`。使用时同时复制 `config/BuffRegistration.ini` 与 `resources/BuffRegistration.xui`。建议使用build.ps1统一整理发布文件和校验值。

## 技能配置

修改 `src/core/BuffSupportConfig.h` 后重新编译，替换客户端中的DLL。INI只控制面板快捷键，不能在运行时启停技能。开关方法见SKILLS.md。

## 常见构建问题

- 提示找不到工具链：确认安装了MSVC v143和Windows SDK，而不只是VS编辑器。
- 使用x64报错：改为Win32；客户端ABI和汇编代码需要32位。
- 替换DLL失败：正常退出客户端后再复制。
- 源码位置或目录名含空格：脚本和工程使用相对路径，并对文件参数单独传递。
