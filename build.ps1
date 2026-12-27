# Compile le mod et l'installe dans les plugins de chaque jeu qu'il prend en charge.
Set-Location $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -products * -latest -property installationPath
$vc = "`"$vs\VC\Auxiliary\Build\vcvars64.bat`""
python tools\fetch_sdk.py | Out-Null
if ($LASTEXITCODE -ne 0) { exit 1 }
python langues\make_langues.py
if ($LASTEXITCODE -ne 0) { exit 1 }
if (-not (Test-Path build\build.ninja)) {
    cmd /c "$vc >nul 2>nul && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release" 2>&1 | Select-Object -Last 5
}
cmd /c "$vc >nul 2>nul && cmake --build build" 2>&1 | Select-Object -Last 30
if ($LASTEXITCODE -ne 0) { exit 1 }
$games = (Get-Content openrac-mod.json -Raw -Encoding UTF8 | ConvertFrom-Json).games.PSObject.Properties.Name
foreach ($game in $games) {
    $dest = "$env:USERPROFILE\OpenRAC\active\$game\data\plugins\haut-contraste"
    New-Item -ItemType Directory -Force $dest | Out-Null
    Copy-Item -Recurse -Force "build\package\haut_contraste\*" $dest
    Copy-Item -Recurse -Force ui $dest  # avec ui\<jeu>\bords, s'ils sont faits ici
    "installe dans $dest"
}
