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
            Write-Host "$Prefix$($Apis[$i]): NO IMAGE, exit code $($processes[$i].ExitCode). $errors"
        }
    }
}

function Compare-Image([string]$Reference, [string]$Name, [float]$Limit, [string]$Description) {
    $rendered = Join-Path $output "$Name.png"
    if (-not (Test-Path $rendered)) { return } # already reported
    if (-not (Test-Path $Reference)) {
        $script:failed = $true
        Write-Host "${Description}: $Reference is missing. Look at $rendered, and if it is right, update the references."
        return
    }
    $map = Join-Path $output "$Name.differences.png"
    $result = & "$build\tools\ImageComparer.exe" $Reference $rendered $Limit.ToString([Globalization.CultureInfo]::InvariantCulture) $map
    if ($LASTEXITCODE -eq 0) {
        Write-Host "${Description}: $result"
    } else {
        $script:failed = $true
        Write-Host "${Description}: DIFFERENT, $result`n    reference:   $Reference`n    rendered:    $rendered`n    differences: $map"
    }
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
if (Test-Path $lavapipe\vulkan-1.dll) { Copy-Item $lavapipe\vulkan-1.dll $copy } # only where Vulkan is not installed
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
Compare-Image $warpReference 'software_vulkan' $otherRenderer 'Vulkan, with the reference of Direct3D 12'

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
            Compare-Image $previous.FullName 'card_d3d12' $sameRenderer "Direct3D 12, with the local reference of $($previous.BaseName)"
        }
    }
} else {
    Write-Host "`nThis PC has no graphics card, so only software rendering was tested."
}

if ($failed) { Write-Host "`nTHE RENDER TEST FAILED."; exit 1 }
Write-Host "`nThe render test passed."
