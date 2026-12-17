
$ErrorActionPreference = "Stop"

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = [System.Text.Encoding]::UTF8

# ==========================================
# KONFIGURACJA
# ==========================================

$Repo = "C:\Users\Takis\source\repos\Project-Alice"
#$Preset = "x64-release-windows-sse"
$Preset = "x64-release-windows"
$BuildDir = "$Repo\out\build\$Preset"
$Desktop = [Environment]::GetFolderPath("Desktop")
$Output = Join-Path $Desktop "Project-Alice-ready"

$VsDevCmd = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"

Write-Host "`n========== PROJECT ALICE BUILD ==========" -ForegroundColor Cyan

# ==========================================
# 1. SPRAWDZENIE ŚRODOWISKA
# ==========================================

if (!(Test-Path $Repo)) {
    throw "Nie znaleziono repozytorium: $Repo"
}

if (!(Test-Path $VsDevCmd)) {
    throw "Nie znaleziono VsDevCmd.bat: $VsDevCmd"
}

Set-Location $Repo

Write-Host "`n[1/7] Ustawianie środowiska Visual Studio x64..." -ForegroundColor Yellow

$VsEnvironment = cmd.exe /c "call `"$VsDevCmd`" -arch=x64 -host_arch=x64 >nul && set"

if ($LASTEXITCODE -ne 0) {
    throw "Nie udało się uruchomić środowiska Visual Studio."
}

foreach ($Line in $VsEnvironment) {
    $Index = $Line.IndexOf("=")
    if ($Index -gt 0) {
        $Name = $Line.Substring(0, $Index)
        $Value = $Line.Substring($Index + 1)
        Set-Item -Path "Env:\$Name" -Value $Value
    }
}

# ==========================================
# 2. WERYFIKACJA ARCHITEKTURY
# ==========================================

Write-Host "`n[2/7] Weryfikacja architektury..." -ForegroundColor Yellow

if ($env:VSCMD_ARG_TGT_ARCH -ne "x64") {
    throw "Błąd: środowisko nie jest ustawione na x64."
}

$Compiler = (Get-Command cl.exe -ErrorAction Stop).Source

if ($Compiler -notmatch "Hostx64\\x64") {
    throw "Nieprawidłowy kompilator: $Compiler"
}

Write-Host "Architektura: x64 OK" -ForegroundColor Green
Write-Host "Kompilator: $Compiler"

# ==========================================
# 3. CMAKЕ
# ==========================================

Write-Host "`n[3/7] Weryfikacja CMake..." -ForegroundColor Yellow

$CMake = Get-Command cmake.exe -ErrorAction Stop

Write-Host "CMake: $($CMake.Source)"
cmake --version

# ==========================================
# 4. KONFIGURACJA PROJEKTU
# ==========================================

Write-Host "`n[4/7] Konfiguracja CMake..." -ForegroundColor Yellow

cmake --preset $Preset

if ($LASTEXITCODE -ne 0) {
    throw "Konfiguracja CMake nie powiodła się."
}

# ==========================================
# 5. KOMPILACJA
# ==========================================

Write-Host "`n[5/7] Kompilowanie Alice i launchera..." -ForegroundColor Yellow

cmake --build $BuildDir --config Release --target Alice launch_alice --parallel

if ($LASTEXITCODE -ne 0) {
    throw "Kompilacja nie powiodła się."
}

# ==========================================
# 6. PRZYGOTOWANIE FOLDERU
# ==========================================

Write-Host "`n[6/7] Przygotowywanie plików..." -ForegroundColor Yellow

function Find-BuildFile {
    param(
        [string]$Name,
        [string[]]$Candidates
    )

    foreach ($Candidate in $Candidates) {
        if (Test-Path $Candidate) {
            return (Resolve-Path $Candidate).Path
        }
    }

    throw "Nie znaleziono pliku $Name. Sprawdzone ścieżki:`n$($Candidates -join "`n")"
}

# Ninja umieszcza pliki bezpośrednio w katalogu builda. Generator Visual Studio
# może natomiast używać dodatkowego katalogu Release.
$Engine = Find-BuildFile "Alice.exe" @(
    "$BuildDir\Alice.exe",
    "$BuildDir\Release\Alice.exe"
)
$Launcher = Find-BuildFile "launch_alice.exe" @(
    "$BuildDir\Launcher\launch_alice.exe",
    "$BuildDir\Launcher\Release\launch_alice.exe"
)
$LuaJIT = "$Repo\libs\luajit.dll"
$Assets = "$Repo\assets"

foreach ($File in @($Engine, $Launcher, $LuaJIT)) {
    if (!(Test-Path $File)) {
        throw "Brak wymaganego pliku: $File"
    }
}

if (!(Test-Path "$Assets\lua\engine")) {
    throw "Nie znaleziono aktualnych assetów Lua."
}

if (Test-Path $Output) {
    Remove-Item $Output -Recurse -Force
}

New-Item -ItemType Directory -Path $Output | Out-Null

Copy-Item $Engine $Output
Copy-Item $Launcher $Output
Copy-Item $LuaJIT $Output
Copy-Item $Assets "$Output\assets" -Recurse

# ==========================================
# 7. WERYFIKACJA KOŃCOWA
# ==========================================

Write-Host "`n[7/7] Weryfikacja gotowego folderu..." -ForegroundColor Yellow

$Required = @(
    "$Output\Alice.exe",
    "$Output\launch_alice.exe",
    "$Output\luajit.dll",
    "$Output\assets\lua\engine"
)

foreach ($Item in $Required) {
    if (!(Test-Path $Item)) {
        throw "Brakuje elementu: $Item"
    }
}

Write-Host "`n==========================================" -ForegroundColor Green
Write-Host "BUILD I PRZYGOTOWANIE ZAKONCZONE!" -ForegroundColor Green
Write-Host "==========================================" -ForegroundColor Green

Write-Host "`nFolder gotowy do skopiowania:"
Write-Host $Output -ForegroundColor Cyan

Write-Host "`nZawartosc:"
Get-ChildItem $Output | Select-Object Name, Mode

Write-Host "`nUruchomienie launchera:"
Write-Host "$Output\launch_alice.exe"

