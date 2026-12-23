param(
    [string]$Body = "test_outputs\doc_body.html",
    [string]$Out  = "docs\Sentinel_Grid_Documentation.pdf"
)

$css = @'
@page { size: A4; margin: 16mm 15mm 18mm 15mm; }
* { box-sizing: border-box; }
body { font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif; font-size: 10pt; line-height: 1.55; color: #1c2635; margin: 0; }
h1 { font-size: 25pt; color: #0b2a45; margin: 0 0 4pt; letter-spacing: -0.4pt; }
h2 { font-size: 15pt; color: #0b3b5c; margin: 18pt 0 6pt; padding-bottom: 3pt; border-bottom: 1.5pt solid #d7e3f0; page-break-after: avoid; }
h3 { font-size: 11.5pt; color: #0e4a70; margin: 12pt 0 4pt; page-break-after: avoid; }
h4 { font-size: 10.5pt; color: #123c5c; margin: 10pt 0 3pt; page-break-after: avoid; }
p { margin: 4pt 0 6pt; orphans: 3; widows: 3; }
strong { color: #0b2a45; }
a { color: #0b5f8a; text-decoration: none; }
hr { border: none; border-top: 1pt solid #d7e3f0; margin: 10pt 0; }
blockquote { margin: 8pt 0; padding: 7pt 10pt; background: #eef6fd; border-left: 3pt solid #2a8bc4; color: #24415c; border-radius: 3pt; page-break-inside: avoid; }
blockquote p { margin: 0; }
code { font-family: Consolas, "Courier New", monospace; font-size: 8.6pt; background: #f1f5f9; padding: 0.5pt 3pt; border-radius: 2pt; color: #123c5c; }
pre { background: #f6f8fb; border: 0.6pt solid #dbe5ef; border-left: 3pt solid #2a8bc4; border-radius: 3pt; padding: 7pt 9pt; overflow: hidden; page-break-inside: avoid; }
pre code { background: none; padding: 0; font-size: 8.2pt; line-height: 1.45; }
table { width: 100%; border-collapse: collapse; margin: 6pt 0 10pt; font-size: 8.6pt; }
thead { background: #eef4fa; }
th { text-align: left; font-weight: 600; color: #0b2a45; }
th, td { border: 0.6pt solid #cfdce9; padding: 3.2pt 4.5pt; vertical-align: top; }
tr { page-break-inside: avoid; }
tbody tr:nth-child(even) { background: #f8fbfd; }
ul, ol { margin: 4pt 0 8pt; padding-left: 16pt; }
li { margin: 1.5pt 0; }
h1 + h2 { font-size: 12pt; font-weight: 500; color: #37536e; border: none; margin-top: 0; padding-bottom: 0; }
'@

$body = [System.IO.File]::ReadAllText((Resolve-Path $Body))
$html = "<!doctype html>`n<html lang='en'>`n<head><meta charset='utf-8'><title>Sentinel Grid - Project Documentation</title><style>$css</style></head>`n<body>`n$body`n</body>`n</html>"
$htmlPath = Join-Path (Get-Location) "test_outputs\doc.html"
[System.IO.File]::WriteAllText($htmlPath, $html, (New-Object System.Text.UTF8Encoding($false)))

$outPath = Join-Path (Get-Location) $Out
$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$uri = ([System.Uri]::new($htmlPath)).AbsoluteUri
& $edge --headless=new --disable-gpu --no-pdf-header-footer --print-to-pdf-no-header "--print-to-pdf=$outPath" "--user-data-dir=$env:TEMP\edge_pdf_profile" $uri 2>&1 | Select-Object -Last 2
for ($i = 0; $i -lt 20 -and -not (Test-Path $outPath); $i++) { Start-Sleep -Milliseconds 500 }
if (Test-Path $outPath) { "PDF written: $outPath (" + (Get-Item $outPath).Length + " bytes)" } else { "PDF not created" }
