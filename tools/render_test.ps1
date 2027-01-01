# Render test: renders an image with an application on every graphics API, and tells whether it looks as it has to.
# - In software rendering mode, the images are compared with references that are stored with the sources: one by WARP
#   (Direct3D 12 and 11) and one by lavapipe (Vulkan).
# - If the PC has a graphics card, the APIs also render on it, and are compared with Direct3D 12 there. Cards differ too
#   much for a reference that fits all of them. The one in the subfolder "local" is what this card rendered before.
# With -Update, the new images replace the references.
param(
    [Parameter(Mandatory)][string]$Program, # in "build\bin\<configuration>", where the build puts it
    [Parameter(Mandatory)][string]$References, # their folder
    [string]$Options, # what else the application needs, for example to place the camera
    [int]$Frame = 30,
    [switch]$Update
)
$ErrorActionPreference = 'Stop'

# The value is what ImageComparer prints. Renderers that round differently stay far below the first one, and WARP and
# lavapipe just below the second one. Mistakes that a person notices are above both.
$sameRenderer = 0.02
$otherRenderer = 0.05

if (-not (Test-Path $Program)) { throw "$Program is missing. Build it first." }
$Program = (Get-Item $Program).FullName
$build = (Get-Item $Program).Directory.Parent.Parent.FullName
$output = Join-Path $build 'render_test'
if (Test-Path $output) { Remove-Item -Recurse $output }
New-Item -ItemType Directory -Force $output, $References | Out-Null
$References = (Get-Item $References).FullName
$local = Join-Path $References 'local'
$script:failed = $false
$script:results = @() # for GitHub's page of the run
$script:differences = @() # for the overview

function Write-Result([string]$Description, [string]$Result) {
    Write-Host "${Description}: $Result"
    $script:results += "| $Description | $(($Result -split "`n")[0]) |"
}

# Returns when all APIs are done
function Save-Images([string]$From, [string[]]$Apis, [string]$Prefix, [string]$MoreOptions) {
    $processes = foreach ($api in $Apis) {
        $file = Join-Path $output "$Prefix$api"
        $process = Start-Process $From -PassThru -WindowStyle Hidden -WorkingDirectory (Join-Path $build 'run') `
            -RedirectStandardOutput "$file.log" -RedirectStandardError "$file.errors.log" `
            -ArgumentList "-api $api -unattended -deterministic -screenshot `"$file.png`" $Frame $MoreOptions $Options"
        $process.Handle | Out-Null # without this, the exit code gets lost
        $process
    }
    for ($i = 0; $i -lt $Apis.Count; $i++) {
        if (-not $processes[$i].WaitForExit(600000)) { $processes[$i].Kill(); $processes[$i].WaitForExit() }
        if ($processes[$i].ExitCode -ne 0) {
            $script:failed = $true
            $errors = Get-Content (Join-Path $output "$Prefix$($Apis[$i]).errors.log") -Raw
            Write-Result "$Prefix$($Apis[$i])" "NO IMAGE, exit code $($processes[$i].ExitCode). $errors"
        }
    }
}

function Compare-Image([string]$Reference, [string]$Name, [float]$Limit, [string]$Description, [string]$MapName = $Name) {
    $rendered = Join-Path $output "$Name.png"
    if (-not (Test-Path $rendered)) { return } # already reported
    if (-not (Test-Path $Reference)) {
        $script:failed = $true
        $script:differences += @{ Description = $Description; Rendered = $rendered }
        Write-Result $Description "$(Split-Path $Reference -Leaf) is missing. Look at $rendered, and if it is right, update the references."
        return
    }
    $map = Join-Path $output "$MapName.differences.png"
    $result, $multiplier = & "$build\tools\ImageComparer.exe" $Reference $rendered $Limit.ToString([Globalization.CultureInfo]::InvariantCulture) $map
    if ($LASTEXITCODE -eq 0) {
        Write-Result $Description $result
    } else {
        $script:failed = $true
        $script:differences += @{ Description = "$Description, $result"; Reference = $Reference; Rendered = $rendered; Differences = $map; Multiplier = $multiplier }
        $files = "`n    reference:   $Reference`n    rendered:    $rendered"
        if ($multiplier) { $files += "`n    differences: $map (${multiplier}x)" } # not if the sizes differ
        Write-Result $Description "DIFFERENT, $result$files"
    }
}

# One image with everything that differs: a row for each comparison
function Save-Overview([string]$File) {
    Add-Type -AssemblyName System.Drawing
    $columns = 'Reference', 'Rendered', 'Differences'
    $first = [Drawing.Image]::FromFile($differences[0].Rendered)
    $width = $first.Width; $height = $first.Height; $first.Dispose()
    $gap = 70 # for two lines of text
    $overview = New-Object Drawing.Bitmap ($width * $columns.Count), (($height + $gap) * $differences.Count), ([Drawing.Imaging.PixelFormat]::Format24bppRgb) # black, not transparent
    $graphics = [Drawing.Graphics]::FromImage($overview)
    $font = New-Object Drawing.Font 'Segoe UI', 16
    for ($row = 0; $row -lt $differences.Count; $row++) {
        $y = $row * ($height + $gap)
        $graphics.DrawString($differences[$row].Description, $font, [Drawing.Brushes]::White, 0, $y + 4)
        for ($column = 0; $column -lt $columns.Count; $column++) {
            $text = $columns[$column]
            if ($text -eq 'Differences' -and $differences[$row].Multiplier) { $text += " ($($differences[$row].Multiplier)x)" }
            $graphics.DrawString($text, $font, [Drawing.Brushes]::White, $column * $width, $y + 34)
            $path = $differences[$row][$columns[$column]]
            if ($path -and (Test-Path $path)) {
                $image = [Drawing.Image]::FromFile($path)
                $graphics.DrawImage($image, $column * $width, $y + $gap, $width, $height)
                $image.Dispose()
            }
        }
    }
    $overview.Save($File)
    $graphics.Dispose(); $overview.Dispose()
}

# WARP only replaces the one of Windows if it is next to the program
$tools = Join-Path $build 'tools'
$getRenderer = Join-Path $PSScriptRoot '..\graphics\tests\get_software_renderer.ps1'
$warp = & $getRenderer warp $tools
$lavapipe = & $getRenderer lavapipe $tools
$copy = Join-Path $output 'program'
New-Item -ItemType Directory $copy | Out-Null
Copy-Item (Join-Path (Split-Path $Program) '*') $copy -Include *.exe, *.dll
Copy-Item $warp\*.dll $copy
if (Test-Path $lavapipe\vulkan-1.dll) { Copy-Item $lavapipe\vulkan-1.dll $copy } # not on a PC that has Vulkan
$env:VK_DRIVER_FILES = "$lavapipe\lvp_icd.x86_64.json"
Write-Host 'Software rendering mode. This takes about a minute.'
Save-Images (Join-Path $copy (Split-Path $Program -Leaf)) 'd3d12', 'd3d11', 'vulkan' 'software_' '-software-renderer'
$env:VK_DRIVER_FILES = $null
Remove-Item -Recurse $copy

$warpReference = Join-Path $References "d3d12_$(Split-Path $warp -Leaf).png"
$lavapipeReference = Join-Path $References "vulkan_$(Split-Path $lavapipe -Leaf).png"
if ($Update -and -not $failed) {
    Remove-Item (Join-Path $References '*.png')
    Copy-Item (Join-Path $output 'software_d3d12.png') $warpReference
    Copy-Item (Join-Path $output 'software_vulkan.png') $lavapipeReference
}
Compare-Image $warpReference 'software_d3d12' $sameRenderer 'Direct3D 12'
Compare-Image $warpReference 'software_d3d11' $sameRenderer 'Direct3D 11'
Compare-Image $lavapipeReference 'software_vulkan' $sameRenderer 'Vulkan'
Compare-Image $warpReference 'software_vulkan' $otherRenderer 'Vulkan, with the reference of Direct3D 12' 'software_vulkan_d3d12'

# Microsoft's (1414) are the basic driver and the screen of a virtual machine
$card = Get-CimInstance Win32_VideoController |
    Where-Object { $_.PNPDeviceID -like 'PCI\*' -and $_.PNPDeviceID -notlike 'PCI\VEN_1414*' } |
    Sort-Object AdapterRAM | Select-Object -Last 1
if ($card) {
    Write-Host "`n$($card.Name)"
    Save-Images $Program 'd3d12', 'd3d11', 'vulkan', 'd3d9', 'd3d9on12' 'card_' ''
    $cardReference = Join-Path $output 'card_d3d12.png'
    Compare-Image $cardReference 'card_d3d11' $sameRenderer 'Direct3D 11'
    Compare-Image $cardReference 'card_vulkan' $sameRenderer 'Vulkan'
    Compare-Image $cardReference 'card_d3d9' $sameRenderer 'Direct3D 9'
    Compare-Image $cardReference 'card_d3d9on12' $sameRenderer 'Direct3D 9On12'

    if (Test-Path $cardReference) {
        $previous = Get-ChildItem $local -Filter "$($card.Name), driver *.png" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
        if ($Update -or -not $previous) {
            New-Item -ItemType Directory -Force $local | Out-Null
            $previous | Remove-Item
            $new = Join-Path $local "$($card.Name), driver $($card.DriverVersion).png"
            Copy-Item $cardReference $new
            Write-Host "Direct3D 12: stored as local reference, $new"
        } else {
            $description = "Direct3D 12, with the local reference of $($previous.BaseName)"
            if ($previous.BaseName -notlike "*driver $($card.DriverVersion)") { $description += ", now $($card.DriverVersion)" }
            Compare-Image $previous.FullName 'card_d3d12' $sameRenderer $description
        }
    }
} else {
    Write-Host "`nThis PC has no graphics card, so only software rendering was tested."
}

if ($env:GITHUB_STEP_SUMMARY) {
    $lines = @('### Render test', '', '| Comparison | Difference |', '|---|---|') + $results + ''
    [IO.File]::AppendAllLines($env:GITHUB_STEP_SUMMARY, [string[]]$lines) # without the byte order mark of Out-File
}
if ($differences) {
    $overview = Join-Path $output 'render_test.png'
    Save-Overview $overview
    Write-Host "`nAll differences in one image: $overview"
}
if ($failed) { Write-Host "`nTHE RENDER TEST FAILED."; exit 1 }
Write-Host "`nThe render test passed."
