# Verifies that the line-range tables of a code-guide chapter cover every
# line of each source file exactly once.
#
# Usage:  .\verify_coverage.ps1 -Markdown docs\code\01-monitor-h-trace.md
#
# Expected section format:
#   ## `relative/path.ext` -- role (123 lines)
# (-- stands for any text; the file name and "(N lines)" are what matters)
# followed by markdown tables whose first column is `12` or `12-34` (en dash
# or hyphen, inclusive, 1-based). Numbers must match the real file length.

param(
    [Parameter(Mandatory = $true)]
    [string]$Markdown
)

$text = [System.IO.File]::ReadAllText((Resolve-Path $Markdown))
$lines = $text -split "`r?`n"

$sections = @()
$current = $null
foreach ($line in $lines) {
    if ($line -match '^##\s+`([^`]+)`.*\((\d+)\s+lines?\)') {
        if ($current) { $sections += $current }
        $current = [pscustomobject]@{ File = $Matches[1]; Count = [int]$Matches[2]; Ranges = @() }
        continue
    }
    if ($line -match '^##\s') {
        if ($current) { $sections += $current }
        $current = $null
        continue
    }
    # \u2013 is the en dash used in the guide tables; keep this file ASCII-only.
    if ($current -and $line -match '^\|\s*(\d+)\s*(?:\u2013|-)?\s*(\d+)?\s*\|') {
        $from = [int]$Matches[1]
        $to = if ($Matches[2]) { [int]$Matches[2] } else { $from }
        $current.Ranges += , @($from, $to)
    }
}
if ($current) { $sections += $current }

if ($sections.Count -eq 0) {
    Write-Host "No '## \`file\` -- role (N lines)' sections found in $Markdown" -ForegroundColor Red
    exit 1
}

$failed = $false
foreach ($section in $sections) {
    $seen = New-Object int[] ($section.Count + 2)
    $outOfRange = @()
    foreach ($range in $section.Ranges) {
        for ($n = $range[0]; $n -le $range[1]; $n++) {
            if ($n -lt 1 -or $n -gt $section.Count) { $outOfRange += $n; continue }
            $seen[$n]++
        }
    }
    $missing = @()
    for ($n = 1; $n -le $section.Count; $n++) { if ($seen[$n] -eq 0) { $missing += $n } }
    $dupes = @()
    for ($n = 1; $n -le $section.Count; $n++) { if ($seen[$n] -gt 1) { $dupes += $n } }

    $status = if (-not $missing -and -not $dupes -and -not $outOfRange) { "OK" } else { "FAIL" }
    Write-Host ("{0,-4} {1}  ({2} lines, {3} ranges)" -f $status, $section.File, $section.Count, $section.Ranges.Count)
    if ($missing) { Write-Host ("     missing: " + (($missing | Select-Object -First 30) -join ", ")) -ForegroundColor Yellow; $failed = $true }
    if ($dupes) { Write-Host ("     duplicated: " + (($dupes | Select-Object -First 30) -join ", ")) -ForegroundColor Yellow; $failed = $true }
    if ($outOfRange) { Write-Host ("     out of range: " + (($outOfRange | Select-Object -First 30) -join ", ")) -ForegroundColor Yellow; $failed = $true }
}

if ($failed) { exit 1 } else { Write-Host "All files fully covered." -ForegroundColor Green; exit 0 }
