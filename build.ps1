param([switch]$Test)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -Force -ItemType Directory build | Out-Null
    $flags = @('-std=c++17','-O3','-static','-s','-Wl,--no-insert-timestamp')
    $libs = @('-lgdiplus','-lgdi32','-lcomdlg32','-lshell32','-lole32','-luuid')
    $compiler = (Get-Command g++ -CommandType Application).Source
    if ((& $compiler -dumpmachine) -notmatch '^x86_64-w64-mingw32') {
        throw 'Use the x86_64 MinGW-w64 toolchain.'
    }
    & $compiler @flags -shared -o 'build/Reef Winds 4.dll' src/Winds4.cpp @libs
    if ($LASTEXITCODE) { throw 'Instrument build failed' }
    if ($Test) {
        & $compiler @flags -o build/test.exe tests/gate.cpp @libs
        if ($LASTEXITCODE) { throw 'Test build failed' }
        & ./build/test.exe
        if ($LASTEXITCODE) { throw 'Gate regression failed' }
        & $compiler @flags -o build/menu.exe tests/menu.cpp @libs
        if ($LASTEXITCODE) { throw 'Menu test build failed' }
        & ./build/menu.exe
        if ($LASTEXITCODE) { throw 'Menu regression failed' }
    }
} finally { Pop-Location }
