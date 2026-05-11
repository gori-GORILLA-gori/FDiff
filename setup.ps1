Write-Host "--- FastDiff External Libraries Setup ---" -ForegroundColor Cyan

# --- 1. プロジェクト直下の assets フォルダの処理 ---
# Push-Location する前に実行することで FDiff/assets に作成される
if (!(Test-Path "assets")) {
    New-Item -ItemType Directory -Path "assets"
    Write-Host "Created: assets/" -ForegroundColor Gray
}

$fontPath = "assets/NotoSansJP-Regular.otf"
if (!(Test-Path $fontPath)) {
    Write-Host "Downloading Japanese Font..." -ForegroundColor Yellow
    $url = "https://github.com/googlefonts/noto-cjk/raw/main/Sans/OTF/Japanese/NotoSansCJKjp-Regular.otf"
    try {
        Invoke-WebRequest -Uri $url -OutFile $fontPath -ErrorAction Stop
        Write-Host "Successfully downloaded to $fontPath" -ForegroundColor Green
    } catch {
        Write-Host "Failed to download font." -ForegroundColor Red
    }
}

# --- 2. external フォルダの処理 ---
if (!(Test-Path "external")) {
    New-Item -ItemType Directory -Path "external"
}

Push-Location "external"

# Dear ImGui
if (!(Test-Path "imgui")) {
    Write-Host "Downloading Dear ImGui..." -ForegroundColor Yellow
    git clone --depth 1 -b docking https://github.com/ocornut/imgui.git
}

# dtl
if (!(Test-Path "dtl")) {
    Write-Host "Downloading dtl..." -ForegroundColor Yellow
    git clone --depth 1 https://github.com/cubicdaiya/dtl.git
}

# GLFW
if (!(Test-Path "glfw")) {
    Write-Host "Downloading GLFW..." -ForegroundColor Yellow
    git clone --depth 1 https://github.com/glfw/glfw.git
}

Pop-Location

Write-Host "--- Setup Complete! ---" -ForegroundColor Green