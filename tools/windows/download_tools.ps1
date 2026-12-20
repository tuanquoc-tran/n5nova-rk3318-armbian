# Tải lại DriverAssistant + RKDevTool từ trang chính thức Radxa và kiểm tra SHA256.
# Chạy trong PowerShell:  powershell -ExecutionPolicy Bypass -File .\download_tools.ps1
$files = @{
  "DriverAssitant_v5.14.zip"       = "ffc71ccf8aa40afe74b485393dc5572e431b6ecc84b13eee5360907c7ec84276"
  "RKDevTool_Release_v2.96_zh.zip" = "9778640d5f7c5aa98c1cf6413a380a74e61186c5b512bdb4fe3ac07cd8a368fb"
}
foreach ($name in $files.Keys) {
  $url = "https://dl.radxa.com/tools/windows/$name"
  if (-not (Test-Path $name)) { Write-Host "Tải $url"; Invoke-WebRequest -Uri $url -OutFile $name }
  $h = (Get-FileHash $name -Algorithm SHA256).Hash.ToLower()
  if ($h -eq $files[$name]) { Write-Host "OK   $name" } else { Write-Host "SAI  $name ($h) - file có thể đã được cập nhật hoặc hỏng" }
}
