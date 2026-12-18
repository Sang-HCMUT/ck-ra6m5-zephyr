# Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0
#
# Layer 3 test run on a real CK-RA6M5. Builds, flashes and checks every
# hardware test with twister, one image at a time, over the J-Link OB and the
# console COM port.
#
# Usage (from anywhere):
#   .\ck-ra6m5-zephyr\scripts\hw_test.ps1 -Port COM5
#   .\ck-ra6m5-zephyr\scripts\hw_test.ps1 -Port COM5 -Loopback   # PMOD2 pin 9 <-> pin 10 wired
#   .\ck-ra6m5-zephyr\scripts\hw_test.ps1 -Port COM5 -Only i2c   # one group

param(
	[Parameter(Mandatory = $true)][string]$Port,
	[switch]$Loopback,
	[ValidateSet("all", "console", "driver", "i2c", "ob1203", "flash", "gpio", "sample")]
	[string]$Only = "all",
	[string]$JLinkDir = "C:\Program Files\SEGGER\JLink_V924a"
)

$ErrorActionPreference = "Stop"

$Repo = Split-Path -Parent $PSScriptRoot
$Top = Split-Path -Parent $Repo
$Zephyr = Join-Path $Top "deps\zephyr"
$Overlays = Join-Path $Repo "tests\boards\ck_ra6m5\overlays"
$OutRoot = Join-Path $Top "build\hw"
$Stamp = Get-Date -Format "yyyyMMdd-HHmmss"

if (-not (Test-Path (Join-Path $JLinkDir "JLink.exe"))) {
	throw "JLink.exe not found in $JLinkDir (pass -JLinkDir)"
}
$env:PATH = "$JLinkDir;$env:PATH"

# Name -> test roots and extra twister arguments
$Groups = [ordered]@{
	console = @{ T = @("$Zephyr\samples\hello_world"); Extra = @() }
	driver  = @{ T = @("$Repo\tests\unit\ob1203_conv", "$Repo\tests\drivers\sensor\ob1203"); Extra = @() }
	i2c     = @{ T = @("$Repo\tests\boards\ck_ra6m5\i2c_bus"); Extra = @() }
	ob1203  = @{ T = @("$Repo\tests\boards\ck_ra6m5\ob1203"); Extra = @() }
	flash   = @{ T = @("$Zephyr\tests\drivers\flash\common"); Extra = @() }
	gpio    = @{
		T = @("$Zephyr\tests\drivers\gpio\gpio_basic_api")
		Extra = @("-x", "EXTRA_DTC_OVERLAY_FILE=$($Overlays -replace '\\', '/')/gpio_loopback.overlay",
			  "--fixture", "gpio_loopback")
	}
	sample  = @{ T = @("$Repo\samples\ob1203"); Extra = @() }
}

if ($Only -ne "all") {
	$Groups = [ordered]@{ $Only = $Groups[$Only] }
} elseif (-not $Loopback) {
	Write-Host "gpio group skipped: wire PMOD2 (J5) pin 9 to pin 10 and pass -Loopback" -ForegroundColor Yellow
	$Groups.Remove("gpio")
}

Push-Location $Top
$Summary = @()
try {
	foreach ($Name in $Groups.Keys) {
		$G = $Groups[$Name]
		$Out = Join-Path $OutRoot "$Stamp\$Name"
		$TwArgs = @("twister", "-p", "ck_ra6m5", "--device-testing", "--device-serial", $Port,
			    "--device-flash-timeout", "120", "-O", $Out, "--inline-logs")
		foreach ($T in $G.T) { $TwArgs += @("-T", $T) }
		$TwArgs += $G.Extra

		Write-Host "`n=== $Name ===" -ForegroundColor Cyan
		& west @TwArgs
		$Code = $LASTEXITCODE
		$Summary += [pscustomobject]@{ Group = $Name; Result = $(if ($Code -eq 0) { "PASS" } else { "FAIL" }); Report = "$Out\twister.json" }
	}
} finally {
	Pop-Location
}

Write-Host "`n=== Summary ($Stamp) ===" -ForegroundColor Cyan
$Summary | Format-Table -AutoSize
Write-Host "Logs: $OutRoot\$Stamp\<group>\ck_ra6m5_*\...\handler.log"
Write-Host "Copy the summary and the failing handler.log into docs/journal/day7.md"
