# ==========================================
# Скрипт выгрузки Kroshik на GitHub
# ==========================================

# 1. Настройки
$RepoUrl = "https://github.com/ChmonyaStudio/Kroshik.git"
$CommitMessage = "Update: " + (Get-Date -Format "yyyy-MM-dd HH:mm:ss")

# 2. Файлы и папки, которые НЕ выгружаем (библиотеки, мусор, бинарники)
$IgnoreList = @(
    "imgui/", 
    "kiero/", 
    "nlohmann/", 
    "stb/", 
    "packages/", 
    "x64/", 
    "Kroshik v2/", 
    "*.obj", 
    "*.lib", 
    "*.dll", 
    "*.pdb", 
    "*.ilk", 
    "*.log", 
    "*.vcxproj.user", 
    "*.slnx"
)

# 3. Проверка, что Git инициализирован
if (-not (Test-Path .git)) {
    Write-Host "[!] Git не инициализирован. Запускаю git init..." -ForegroundColor Yellow
    git init
    git remote add origin $RepoUrl
}

# 4. Создаем .gitignore (чтобы Git сам не тащил мусор)
$GitIgnoreContent = @"
# Ignore binaries and build artifacts
*.obj
*.lib
*.dll
*.pdb
*.ilk
*.exe
*.log
*.vcxproj.user

# Ignore build folders
x64/
Debug/
Release/
.vs/
Kroshik v2/
Kroshik v2_MD.tlog/

# Ignore third-party libraries (ExLoader will download them)
imgui/
kiero/
nlohmann/
stb/
packages/
"@
Set-Content -Path ".gitignore" -Value $GitIgnoreContent

# 5. Добавляем все файлы, КРОМЕ игнорируемых
Write-Host "[*] Добавление файлов в Git..." -ForegroundColor Cyan
git add .
git status

# 6. Коммит и пуш
Write-Host "[*] Коммит: $CommitMessage" -ForegroundColor Cyan
git commit -m "$CommitMessage"

Write-Host "[*] Отправка на GitHub..." -ForegroundColor Cyan
git push -u origin master --force

Write-Host "[OK] Готово! Проверь репозиторий: $RepoUrl" -ForegroundColor Green