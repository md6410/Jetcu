<#
Runs after every build in Keil: finish.ps1 <the .axf>

Looks at the program before it can reach the board. For the program of the ECU it also does the
work of firmware/lib/update/image.py: it writes size, check value and version into the head,
in the .axf itself, because the loader starts nothing without them, and makes the .ecu for the
Station page. Works with the PowerShell that every Windows 10 has.
#>
param([Parameter(Mandatory = $true)][string]$Axf, [string]$Version = "")
$ErrorActionPreference = "Stop"

function Stop-Build([string]$why) {
	Write-Host "error: $why"
	Write-Host "Do NOT load this program."
	exit 1
}

try {
	$Axf = (Resolve-Path -LiteralPath $Axf).ProviderPath
	$elf = [IO.File]::ReadAllBytes($Axf)
	function U32([byte[]]$d, [long]$at) { [long][BitConverter]::ToUInt32($d, [int]$at) }
	function U16([byte[]]$d, [long]$at) { [long][BitConverter]::ToUInt16($d, [int]$at) }
	if ((U32 $elf 0) -ne 0x464C457F -or $elf[4] -ne 1 -or (U16 $elf 18) -ne 40) { Stop-Build "this is not a program for an Arm processor" }

	# What a programmer writes into the flash: address, place in the file, length
	$parts = @()
	$first = U32 $elf 28; $each = U16 $elf 42; $count = U16 $elf 44
	for ($i = 0; $i -lt $count; $i++) {
		$p = $first + $i * $each
		$length = U32 $elf ($p + 16)
		if ((U32 $elf $p) -eq 1 -and $length -gt 0) {
			$parts += [pscustomobject]@{ Address = (U32 $elf ($p + 12)); Offset = (U32 $elf ($p + 4)); Length = $length }
		}
	}
	$parts = @($parts | Sort-Object Address)
	if ($parts.Count -eq 0) { Stop-Build "there is nothing in the program" }

	$loader = $parts[0].Address -eq 0x70000000
	if ($loader) { $base = 0x70000000; $room = 0x12000; $table = 0x2000 } else { $base = 0x70020000; $room = 0x100000; $table = 0x400 }
	$end = $base
	foreach ($p in $parts) {
		if ($p.Address -lt $end) { Stop-Build ("something is at the wrong place: 0x{0:X8}" -f $p.Address) }
		$end = $p.Address + $p.Length
	}
	if ($parts[0].Address -ne $base -or $end -gt $base + $room) { Stop-Build ("the program is at 0x{0:X8} to 0x{1:X8}. Is the right scatter file set?" -f $parts[0].Address, $end) }
	$size = [long][Math]::Ceiling(($end - $base) / 4) * 4
	$image = New-Object byte[] $size
	for ($i = 0; $i -lt $size; $i++) { $image[$i] = 255 }
	foreach ($p in $parts) { [Array]::Copy($elf, $p.Offset, $image, $p.Address - $base, $p.Length) }

	# The names in the program and their addresses
	$names = @{}
	$sections = U32 $elf 32; $each = U16 $elf 46; $count = U16 $elf 48
	for ($i = 0; $i -lt $count; $i++) {
		$h = $sections + $i * $each
		if ((U32 $elf ($h + 4)) -ne 2) { continue }
		$from = U32 $elf ($h + 16); $to = $from + (U32 $elf ($h + 20))
		$text = U32 $elf ($sections + (U32 $elf ($h + 24)) * $each + 16)
		for ($s = $from; $s -lt $to; $s += 16) {
			if ($elf[$s + 12] -lt 16) { continue }                   # only those that all files can see
			$a = [int]($text + (U32 $elf $s)); $b = $a
			while ($elf[$b] -ne 0) { $b++ }
			$names[[Text.Encoding]::ASCII.GetString($elf, $a, $b - $a)] = U32 $elf ($s + 4)
		}
	}
	function Address-Of([string]$name) {
		if (-not $names.ContainsKey($name)) { Stop-Build "$name is missing" }
		$names[$name]
	}

	# Would it start, and is everything where the program expects it?
	$reset = Address-Of "Reset_Handler"
	if ((U32 $image $table) -ne 0x20004000) { Stop-Build "the vector table is not at its place" }
	if ((U32 $image ($table + 4)) -ne ($reset -bor 1)) { Stop-Build "the first vector is not Reset_Handler" }
	if ($reset -lt $base) { Stop-Build "Reset_Handler is not in the flash" }
	foreach ($n in "jl_rt_flash_erase", "jl_rt_flash_write", "jl_rt_watchdog_feed", "jl_rt_time_start") {
		if ((Address-Of $n) -ge 0x20000) { Stop-Build "$n is not in the ITCM: the flash cannot be written from there" }
	}
	if (-not $loader -and (Address-Of "jl_motor_step") -ge 0x20000) { Stop-Build "the motor control is not in the ITCM" }
	foreach ($n in $names.Keys) {
		if ($n -match '^Load\$\$(FAST|DATA)\$\$Base$' -and ($names[$n] % 4 -ne 0 -or $names[$n] -lt $base -or $names[$n] -gt $end)) { Stop-Build "$n is wrong" }
	}

	if ($loader) {
		if ((U32 $image 0) -ne 0x42464346) { Stop-Build "the boot header is missing" }
		if ((U32 $image 0x1000) -ne 0x412000D1 -or (U32 $image 0x1004) -ne $base + $table -or (U32 $image 0x1014) -ne $base + 0x1000) { Stop-Build "the boot table is wrong" }
		if ($size -ne 0x12000) { Stop-Build "the empty journal is missing" }
		for ($i = 0x10000; $i -lt $size; $i++) { if ($image[$i] -ne 255) { Stop-Build "the journal is not empty" } }
		Write-Host "Loader: good. It has to be loaded once per board, before the program."
		exit 0
	}

	if ((U32 $image 0) -ne 0x31494C4A) { Stop-Build "the head of the program is missing" }
	if ((U32 $image 12) -ne $base -or (U32 $image 16) -ne $base + $table) { Stop-Build "the head is for another place" }

	if (-not $Version) {
		$now = Get-Date
		$Version = $now.ToString("yyyy-MM-dd", [Globalization.CultureInfo]::InvariantCulture) + " Keil"
		if (Get-Command git -ErrorAction SilentlyContinue) {
			$ErrorActionPreference = "Continue"
			$commit = & git -C $PSScriptRoot log -1 --date=format:%Y-%m-%d "--format=%cd %h" 2>$null
			if ($LASTEXITCODE -eq 0 -and $commit) {
				$Version = "$commit"
				& git -C $PSScriptRoot diff --quiet HEAD 2>$null
				if ($LASTEXITCODE -ne 0) { $Version += "+" }
			}
			$ErrorActionPreference = "Stop"
		}
		$Version += $now.ToString(" HH:mm", [Globalization.CultureInfo]::InvariantCulture)
	}
	$v = [Text.Encoding]::ASCII.GetBytes($Version)
	for ($i = 0; $i -lt 32; $i++) { $image[32 + $i] = $(if ($i -lt $v.Length -and $i -lt 31) { $v[$i] } else { 0 }) }

	[Array]::Copy([BitConverter]::GetBytes([uint32]$size), 0, $image, 8, 4)
	$lookup = New-Object long[] 256
	for ($i = 0; $i -lt 256; $i++) {
		[long]$c = $i
		for ($k = 0; $k -lt 8; $k++) { if ($c -band 1) { $c = ($c -shr 1) -bxor 3988292384 } else { $c = $c -shr 1 } }
		$lookup[$i] = $c
	}
	[long]$crc = 4294967295
	for ($i = 8; $i -lt $size; $i++) { $crc = ($crc -shr 8) -bxor $lookup[($crc -bxor $image[$i]) -band 255] }
	[Array]::Copy([BitConverter]::GetBytes([uint32]($crc -bxor 4294967295)), 0, $image, 4, 4)

	[Array]::Copy($image, 0, $elf, $parts[0].Offset, 64)
	[IO.File]::WriteAllBytes($Axf, $elf)
	$ecu = [IO.Path]::ChangeExtension($Axf, ".ecu")
	[IO.File]::WriteAllBytes($ecu, $image)
	Write-Host "Program: good. Version $Version, $size bytes."
	Write-Host "For the Station page: $ecu"
	exit 0
} catch {
	Stop-Build "$_"
}
