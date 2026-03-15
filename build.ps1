# build_with_clang.ps1
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Building High-Code Toolchain with LLVM/clang" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 设置LLVM路径
$llvmPath = "F:\Tools\LLVM\bin"
$mingwPath = "F:\Tools\MinGW\bin"  # 仍然需要MinGW的头文件和库
$env:Path = $llvmPath + ";" + $mingwPath + ";" + $env:Path

# 验证编译器
Write-Host "Using compiler:" -ForegroundColor Yellow
clang++ --version
Write-Host ""

# 编译 hcc
Write-Host "[1/3] Building hcc (编译器)..." -ForegroundColor Green
Set-Location hcc
clang++ -std=c++17 -Wall -Wextra -O2 -c *.cpp
if ($LASTEXITCODE -ne 0) { 
    Write-Host "Failed to compile hcc!" -ForegroundColor Red
    Set-Location ..
    exit 1 
}
clang++ -static -o hc.exe *.o
if ($LASTEXITCODE -ne 0) { 
    Write-Host "Failed to link hcc!" -ForegroundColor Red
    Set-Location ..
    exit 1 
}
Remove-Item *.o
Set-Location ..
Write-Host "hcc compiled successfully!" -ForegroundColor Green
Write-Host ""

# 编译 hasm
Write-Host "[2/3] Building hasm (汇编器)..." -ForegroundColor Green
Set-Location hasm
clang++ -Wall -O2 -c hasm.cpp
if ($LASTEXITCODE -ne 0) { 
    Write-Host "Failed to compile hasm!" -ForegroundColor Red
    Set-Location ..
    exit 1 
}
clang++ -static -o hasm.exe hasm.o
if ($LASTEXITCODE -ne 0) { 
    Write-Host "Failed to link hasm!" -ForegroundColor Red
    Set-Location ..
    exit 1 
}
Remove-Item *.o
Set-Location ..
Write-Host "hasm compiled successfully!" -ForegroundColor Green
Write-Host ""

# 编译 hlink
Write-Host "[3/3] Building hlink (链接器)..." -ForegroundColor Green
Set-Location hlink
clang++ -std=c++17 -Wall -Wextra -O2 -Iinclude -c src/*.cpp
if ($LASTEXITCODE -ne 0) { 
    Write-Host "Failed to compile hlink!" -ForegroundColor Red
    Set-Location ..
    exit 1 
}
if (-not (Test-Path bin)) { New-Item -ItemType Directory -Path bin }
clang++ -static -o bin/hlink.exe *.o
if ($LASTEXITCODE -ne 0) { 
    Write-Host "Failed to link hlink!" -ForegroundColor Red
    Set-Location ..
    exit 1 
}
Remove-Item *.o
Set-Location ..
Write-Host "hlink compiled successfully!" -ForegroundColor Green
Write-Host ""

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Executables:" -ForegroundColor Yellow
Get-ChildItem -Path . -Recurse -Include "*.exe" | ForEach-Object { Write-Host "  $($_.FullName)" }