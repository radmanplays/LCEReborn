param(
    [string]$Target = "xbox360_smoke"
)

$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent $PSScriptRoot
$BuildDir = if ($env:LCE_XBOX360_BUILD_DIR) {
    $env:LCE_XBOX360_BUILD_DIR
} else {
    Join-Path $RepoRoot "build/xbox360"
}

if (-not $env:OXDK_DIR) {
    throw "Set OXDK_DIR to a local OXDK checkout."
}
if (-not $env:XDK_DIR) {
    throw "Set XDK_DIR to a legally supplied local Xbox 360 XDK."
}

$ConfigureArguments = @(
    "-S", (Join-Path $RepoRoot "cmake/xbox360"),
    "-B", $BuildDir,
    "-DOXDK_DIR=$($env:OXDK_DIR)",
    "-DXDK_DIR=$($env:XDK_DIR)"
)
& cmake @ConfigureArguments
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& cmake --build $BuildDir --target $Target
exit $LASTEXITCODE
