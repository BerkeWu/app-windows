<#
 在 Windows 上一键构建：编译 -> 核心测试 -> windeployqt -> 便携 zip -> 安装包（需要已安装 Inno Setup 6）
 前置：Visual Studio 2022（含「使用 C++ 的桌面开发」）、CMake、Qt 6（MSVC 2019/2022 64 位，如 C:\Qt\6.6.3\msvc2019_64）
 用法（在工程根目录的 PowerShell 里）：
   .\packaging\build_windows.ps1 -QtDir C:\Qt\6.6.3\msvc2019_64
#>
param(
  [Parameter(Mandatory = $true)][string]$QtDir,
  [string]$Version = "1.1.0-dev",
  [string]$Generator = "Visual Studio 17 2022",
  [string]$VcpkgRoot = ""   # 已装 vcpkg 时填根目录，并先执行 vcpkg install qpdf:x64-windows，即可编进去水印功能
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$tc = @()
if ($VcpkgRoot) { $tc = @("-DCMAKE_TOOLCHAIN_FILE=$VcpkgRoot\scripts\buildsystems\vcpkg.cmake", "-DVCPKG_TARGET_TRIPLET=x64-windows") }
cmake -S . -B build -G $Generator -A x64 "-DCMAKE_PREFIX_PATH=$QtDir" @tc
if ($LASTEXITCODE -ne 0) { throw "cmake 配置失败（退出码 $LASTEXITCODE），见上面的日志" }
cmake --build build --config Release
if ($LASTEXITCODE -ne 0) { throw "编译失败（退出码 $LASTEXITCODE），见上面的日志" }
if (-not (Test-Path build\Release\plt_gui.exe)) { throw "没有生成 build\Release\plt_gui.exe：Qt Widgets/Concurrent 未找到？见上面 cmake 日志" }
# 核心测试（含中文路径用例）；界面测试依赖 poppler 的 pdfinfo，Windows 上跳过
ctest --test-dir build -C Release -R "core|wm" --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "核心测试失败" }

$deploy = Join-Path $root "dist\app"
if (Test-Path $deploy) { Remove-Item $deploy -Recurse -Force }
New-Item -ItemType Directory -Path $deploy | Out-Null
# 各可执行文件由子模块生成，输出目录不同
$guiExe  = "build\Release\plt_gui.exe"
$p2pExe  = "build\plt2pdf-core\Release\plt2pdf.exe"
$wmExe   = "build\watermark-core\Release\pdfwm.exe"
foreach ($f in @($guiExe, $p2pExe)) {
  if (-not (Test-Path $f)) { throw "缺少构建产物: $f" }
}
Copy-Item $guiExe $deploy
Copy-Item $p2pExe $deploy
if (Test-Path $wmExe) {
  # 去水印命令行 + QPDF 运行库（vcpkg 会把依赖 DLL 放在可执行文件旁边）
  Copy-Item $wmExe $deploy
  Get-ChildItem build\Release\*.dll, build\watermark-core\Release\*.dll -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -notmatch "^Qt" } |
    Copy-Item -Destination $deploy -Force
  Copy-Item packaging\watermark_drop.bat $deploy
} else { Write-Warning "未编译 pdfwm（缺少 QPDF），安装包不含去水印功能" }
& "$QtDir\bin\windeployqt.exe" --release --no-translations --no-opengl-sw (Join-Path $deploy "plt_gui.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt 失败" }

$zip = Join-Path $root "dist\HaoyangConverter-portable-$Version.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$deploy\*" -DestinationPath $zip
Write-Host "便携版: $zip"

$iscc = @("$env:ProgramFiles(x86)\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe", "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if ($iscc) {
  & $iscc "/DAppVersion=$Version" "/DDeployDir=$deploy" packaging\installer.iss
  Write-Host "安装包: dist\HaoyangConverter-Setup-$Version.exe"
} else {
  Write-Warning "未找到 Inno Setup 6，已跳过安装包（便携版可直接解压运行）。下载：https://jrsoftware.org/isdl.php"
}
