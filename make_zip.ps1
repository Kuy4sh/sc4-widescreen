# Builds the release zip from a staging folder.
#
# Used by build.bat instead of Compress-Archive, because Compress-Archive on
# Windows PowerShell 5.1:
#   - stores paths with backslashes (Apps\dsound.dll), which some tools on
#     other systems extract as a single file named "Apps\dsound.dll";
#   - stamps every entry with the builder's local time.
# Here every entry gets a forward-slash path and the same UTC timestamp.
#
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File make_zip.ps1 <source folder> <zip file>

param(
    [Parameter(Mandatory = $true)][string]$Source,
    [Parameter(Mandatory = $true)][string]$Destination
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$Source = (Resolve-Path $Source).Path.TrimEnd('\')
if (Test-Path $Destination) { Remove-Item $Destination -Force }

# One timestamp for all entries, in UTC, whole seconds (zip stores 2-second steps).
$now = [DateTimeOffset]::UtcNow
$stamp = New-Object DateTimeOffset($now.Year, $now.Month, $now.Day, $now.Hour, $now.Minute, 0, [TimeSpan]::Zero)

$zip = [System.IO.Compression.ZipFile]::Open($Destination, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    Get-ChildItem -Path $Source -Recurse -File | Sort-Object FullName | ForEach-Object {
        $name = $_.FullName.Substring($Source.Length + 1).Replace('\', '/')
        $entry = $zip.CreateEntry($name, [System.IO.Compression.CompressionLevel]::Optimal)
        $entry.LastWriteTime = $stamp
        $out = $entry.Open()
        try {
            $in = [System.IO.File]::OpenRead($_.FullName)
            try { $in.CopyTo($out) } finally { $in.Dispose() }
        } finally { $out.Dispose() }
    }
} finally {
    $zip.Dispose()
}
