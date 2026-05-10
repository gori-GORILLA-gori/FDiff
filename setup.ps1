# setup.ps1
Write-Host "--- FastDiff External Libraries Setup ---" -ForegroundColor Cyan

# 1. Externalディレクトリの作成
if (!(Test-Path "external")) {
    New-Item -ItemType Directory -Path "external"
}

Push-Location "external"

# 2. Dear ImGui (Gitから取得)
if (!(Test-Path "imgui")) {
    Write-Host "Downloading Dear ImGui..." -ForegroundColor Yellow
    git clone --depth 1 -b docking https://github.com/ocornut/imgui.git
}

# 3. dtl (Diff Template Library - ヘッダのみ)
if (!(Test-Path "dtl")) {
    Write-Host "Downloading dtl..." -ForegroundColor Yellow
    git clone --depth 1 https://github.com/cubicdaiya/dtl.git
}

# 4. GLFW (ビルド済みバイナリを落とすか、ソースを落とすか)
if (!(Test-Path "glfw")) {
    Write-Host "Downloading GLFW..." -ForegroundColor Yellow
    git clone --depth 1 https://github.com/glfw/glfw.git
}

Pop-Location

Write-Host "--- Setup Complete! ---" -ForegroundColor Green