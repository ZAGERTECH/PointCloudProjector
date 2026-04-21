# 配置变量
$Url = "https://github.com/ZAGERTECH/PointCloudProjector/releases/download/Release.260412/depends.ver.260412.zip"
$ZipName = "depends.ver.260412.zip"
$TargetDir = "depends"
$TempDir = "temp_unzip_dir"
$Folders = @("eigen-3.3.8", "nlohmann", "opencv", "rs_driver", "WpdPack_4_1_2")

# 1. 创建目标目录
if (!(Test-Path -Path $TargetDir)) {
    New-Item -ItemType Directory -Path $TargetDir | Out-Null
}

# 2. 下载文件
Write-Host "正在下载 $ZipName ..." -ForegroundColor Cyan
Invoke-WebRequest -Uri $Url -OutFile $ZipName

# 3. 解压缩到临时文件夹
Write-Host "正在解压..." -ForegroundColor Cyan
if (Test-Path -Path $TempDir) { Remove-Item -Path $TempDir -Recurse -Force }
Expand-Archive -Path $ZipName -DestinationPath $TempDir -Force

# 4. 将需要的文件夹移动到 depends 目录
Write-Host "提取需要的文件夹到 $TargetDir ..." -ForegroundColor Cyan
foreach ($folder in $Folders) {
    # 查找对应的文件夹
    $FoundPath = Get-ChildItem -Path $TempDir -Recurse -Directory -Filter $folder | Select-Object -First 1
    if ($FoundPath) {
        Copy-Item -Path $FoundPath.FullName -Destination $TargetDir -Recurse -Force
        Write-Host "已提取: $folder" -ForegroundColor Green
    } else {
        Write-Host "警告: 在压缩包中未找到 $folder" -ForegroundColor Yellow
    }
}

# 5. 清理临时文件
Write-Host "清理临时文件..." -

Read-Host -Prompt "Press Enter to exit"