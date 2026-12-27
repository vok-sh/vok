# SPDX-FileCopyrightText: 2026 Giz Inc.
# SPDX-License-Identifier: Apache-2.0

# Install Vok on Windows: irm https://vok.sh/install.ps1 | iex
# The same steps as https://vok.sh/install: download the official
# installer from its content address, check its SHA-256 against that address
# and run it. The installer verifies the release signature and every file hash.
# Environment: @VARIABLES@_INSTALL (default %USERPROFILE%\@HOME@), @VARIABLES@_VERSION,
#   VOK_INSTALL_PROFILE (@PROFILES_PIPE@, default @DEFAULT_PROFILE@), VOK_WITH (comma-separated components),
#   VOK_YES=1, VOK_ACCESS_TOKEN, NO_MODIFY_PATH, NO_NEXT.
& {
	$ErrorActionPreference = 'Stop'
	[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
	$Site = 'https://vok.sh'
	$DownloadCdn = '@DOWNLOAD_CDN@'
	# Published Windows installers: target, version, installer SHA-256.
	$Releases = @'
@RELEASES@
'@ -split "`n" | Where-Object { $_.Trim() -ne '' }
	# throw, not exit: under irm | iex, exit would close the terminal.
	function Fail($Message) { throw "@COMMAND@-install: $Message" }
	$Arch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'aarch64' } else { 'x86_64' }
	$Target = "$Arch-pc-windows-gnu"
	$Wanted = if ($env:@VARIABLES@_VERSION) { $env:@VARIABLES@_VERSION.Trim() } else { '' }
	if ($Wanted -eq 'latest') {
		$Wanted = ''
		Remove-Item 'Env:@VARIABLES@_VERSION' -ErrorAction SilentlyContinue
	}
	$InstallProfile = if ($env:VOK_INSTALL_PROFILE) { $env:VOK_INSTALL_PROFILE.Trim() } else { '@DEFAULT_PROFILE@' }
	$ValidProfiles = '@PROFILES_PIPE@'.Split('|')
	if ($ValidProfiles -notcontains $InstallProfile) {
		Fail "unknown VOK_INSTALL_PROFILE: $InstallProfile (expected: @PROFILES_CSV@)"
	}
	$Row = $Releases | ForEach-Object { , ($_ -split ' ') } | Where-Object { $_[0] -eq $Target -and ($Wanted -eq '' -or $_[1] -eq $Wanted) } | Select-Object -First 1
	if (-not $Row -and $Arch -eq 'aarch64') {
		$FallbackTarget = 'x86_64-pc-windows-gnu'
		$Row = $Releases | ForEach-Object { , ($_ -split ' ') } | Where-Object { $_[0] -eq $FallbackTarget -and ($Wanted -eq '' -or $_[1] -eq $Wanted) } | Select-Object -First 1
		if ($Row) {
			Write-Host "@COMMAND@-install: native $Target release is not yet published; installing $FallbackTarget (runs under Windows ARM64 emulation)"
			$Target = $FallbackTarget
		}
	}
	if (-not $Row) { Fail "no Vok release for $Target $Wanted. Supported platforms: $Site/download" }
	$Version = $Row[1]; $Digest = $Row[2]
	$ACCESS=''
	$Token = if ($env:VOK_ACCESS_TOKEN) { $env:VOK_ACCESS_TOKEN.Trim() } else { $ACCESS }
	if ($Token -eq '') {
		$ConfigHome = if ($env:XDG_CONFIG_HOME) { $env:XDG_CONFIG_HOME } else { Join-Path $env:USERPROFILE '.config' }
		$TokenFile = Join-Path $ConfigHome 'vokcloud\access-token'
		if (Test-Path $TokenFile) { $Token = (Get-Content -Raw $TokenFile -ErrorAction SilentlyContinue).Trim() }
	}
	if ($Token -ne '' -and $Token -notmatch '^[0-9a-z_]+$') { $Token = '' }
	$Root = if ($env:@VARIABLES@_INSTALL) { $env:@VARIABLES@_INSTALL } else { Join-Path $env:USERPROFILE '@HOME@' }
	if (-not [IO.Path]::IsPathRooted($Root)) { Fail "VOK_INSTALL must be an absolute path: $Root" }
	$Work = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid())
	New-Item -ItemType Directory -Path $Work | Out-Null
	$IsTty = -not [Console]::IsOutputRedirected
	try {
		$Installer = Join-Path $Work '@COMMAND@-installer.exe'
		$SiteOrigin = ([Uri]$Site).GetLeftPart('Authority')
		$DownloadUrls = @()
		if ($Token -eq '' -and $DownloadCdn -match '^https://[^\s]+$') {
			$DownloadUrls += "$($DownloadCdn.TrimEnd('/'))/objects/sha256/$Digest"
		}
		$DownloadUrls += "$Site/objects/sha256/$Digest"
		$Actual = ''
		for ($TryIdx = 0; $TryIdx -lt $DownloadUrls.Count; $TryIdx++) {
			$CurrentUrl = $DownloadUrls[$TryIdx]
			$HasFallback = $TryIdx + 1 -lt $DownloadUrls.Count
			$Resp = $null
			try {
				for ($Hop = 0; $Hop -le 5; $Hop++) {
					$TargetUri = [Uri]$CurrentUrl
					if ($TargetUri.Scheme -ne 'https') { Fail "refusing non-HTTPS redirect: $CurrentUrl" }
					$Req = [Net.HttpWebRequest]::Create($TargetUri)
					$Req.AllowAutoRedirect = $false
					$Req.AutomaticDecompression = [Net.DecompressionMethods]::GZip -bor [Net.DecompressionMethods]::Deflate
					if ($Token -ne '' -and $TargetUri.GetLeftPart('Authority') -eq $SiteOrigin) {
						$Req.Headers.Add('Authorization', "Bearer $Token")
					}
					$Resp = $Req.GetResponse()
					$Code = [int]$Resp.StatusCode
					if ($Code -ge 300 -and $Code -lt 400 -and $Resp.Headers['Location']) {
						$NextUrl = ([Uri]::new($TargetUri, $Resp.Headers['Location'])).AbsoluteUri
						$Resp.Dispose()
						$Resp = $null
						$CurrentUrl = $NextUrl
						continue
					}
					break
				}
				if ($null -eq $Resp) { Fail "too many redirects downloading installer" }
				try {
					$Total = $Resp.ContentLength
					$In = $Resp.GetResponseStream()
					$Out = [IO.File]::Create($Installer)
					$Buf = New-Object byte[] 65536
					[long]$Done = 0
					$LastDraw = [Environment]::TickCount
					try {
						while (($Read = $In.Read($Buf, 0, $Buf.Length)) -gt 0) {
							$Out.Write($Buf, 0, $Read)
							$Done += $Read
							if ($IsTty -and ($Total -le 0 -or ([Environment]::TickCount - $LastDraw) -ge 80 -or $Done -eq $Total)) {
								$LastDraw = [Environment]::TickCount
								$DoneMb = [Math]::Round($Done / 1MB, 1)
								if ($Total -gt 0) {
									$Pct = [Math]::Min(100, [int](($Done * 100) / $Total))
									$TotalMb = [Math]::Round($Total / 1MB, 1)
									$Filled = [int]($Pct / 5)
									$Bar = ('=' * $Filled) + (' ' * (20 - $Filled))
									[Console]::Write("`r  Downloading Vok $Version ($Target)  [$Bar] $Pct%  $DoneMb / $TotalMb MB   ")
								} else {
									[Console]::Write("`r  Downloading Vok $Version ($Target)  $DoneMb MB   ")
								}
							}
						}
						if ($IsTty) {
							$W = 110
							try { if ([Console]::WindowWidth -gt 1) { $W = [Math]::Max(110, [Console]::WindowWidth - 1) } } catch {}
							[Console]::Write("`r" + (' ' * $W) + "`r")
						}
					} finally { $Out.Dispose(); $In.Dispose() }
				} finally { $Resp.Dispose() }
				$Sha = [Security.Cryptography.SHA256]::Create()
				$Stream = [IO.File]::OpenRead($Installer)
				try {
					$Actual = [BitConverter]::ToString($Sha.ComputeHash($Stream)).Replace('-', '').ToLowerInvariant()
				} finally { $Stream.Dispose(); $Sha.Dispose() }
				if ($Actual -eq $Digest) { break }
				if (-not $HasFallback) { Fail "the installer SHA-256 is $Actual, not $Digest; nothing was installed" }
			} catch {
				if (-not $HasFallback) { throw }
			}
		}
		if ($Actual -ne $Digest) { Fail "the installer SHA-256 is $Actual, not $Digest; nothing was installed" }
		# Move any stale bin\vok.exe aside inside an owned Vok root so a failed install restores it cleanly.
		$ExistingBin = Join-Path $Root 'bin\vok.exe'
		$BackupBin = "$ExistingBin.old"
		$MovedBackup = $false
		$IsOwnedRoot = ($Root -eq (Join-Path $env:USERPROFILE '.vok')) -or
			(Test-Path (Join-Path $Root 'active-toolchain')) -or
			(Test-Path (Join-Path $Root '.vok-install')) -or
			(Test-Path (Join-Path $Root 'versions'))
		if ((Test-Path $ExistingBin) -and $IsOwnedRoot) {
			Remove-Item -Force $BackupBin -ErrorAction SilentlyContinue
			Move-Item -Force $ExistingBin $BackupBin -ErrorAction SilentlyContinue
			if (Test-Path $BackupBin) { $MovedBackup = $true }
		}
		$PrevEAP = $ErrorActionPreference
		$ErrorActionPreference = 'Continue'
		try {
			& $Installer --root $Root
			$InstallCode = $LASTEXITCODE
		} finally {
			$ErrorActionPreference = $PrevEAP
		}
		if ($InstallCode -ne 0) {
			if ($MovedBackup -and -not (Test-Path $ExistingBin) -and (Test-Path $BackupBin)) {
				Move-Item -Force $BackupBin $ExistingBin -ErrorAction SilentlyContinue
			}
			Fail 'the installer failed; the previous version, if any, stays active'
		}
		if ($MovedBackup) { Remove-Item -Force $BackupBin -ErrorAction SilentlyContinue }
	} finally { Remove-Item -Recurse -Force $Work -ErrorAction SilentlyContinue }
	$Bin = Join-Path $Root 'bin'
	$PathAdded = $false
	if (-not $env:NO_MODIFY_PATH) {
		$UserPath = [Environment]::GetEnvironmentVariable('Path', 'User')
		$Entries = if ([string]::IsNullOrEmpty($UserPath)) { @() } else { $UserPath -split ';' }
		if ($Entries -notcontains $Bin) {
			$NewPath = if ([string]::IsNullOrEmpty($UserPath)) { $Bin } else { "$Bin;$UserPath" }
			[Environment]::SetEnvironmentVariable('Path', $NewPath, 'User')
			$PathAdded = $true
		}
	}
	$env:Path = "$Bin;$env:Path"
	$VokExe = Join-Path $Bin 'vok.exe'
	# Pin verification and component setup to the newly installed version so a package.json in the current directory never hijacks install.
	$PrevVersion = $env:@VARIABLES@_VERSION
	$env:@VARIABLES@_VERSION = $Version
	try {
		$PrevEAP = $ErrorActionPreference
		$ErrorActionPreference = 'Continue'
		try {
			& $VokExe --version | Out-Null
			$VerCode = $LASTEXITCODE
		} finally {
			$ErrorActionPreference = $PrevEAP
		}
		if ($VerCode -ne 0) { Fail "installed vok.exe failed verification (exit $VerCode)" }
		Set-Content -Path (Join-Path $Root '.vok-install') -Value "vok $Version" -ErrorAction SilentlyContinue
		if ($InstallProfile -ne 'minimal' -or $env:VOK_WITH) {
			$CompArgs = @('component', 'add')
			if ($InstallProfile -ne 'minimal') { $CompArgs += @('--profile', $InstallProfile) }
			if ($env:VOK_WITH) { $CompArgs += ($env:VOK_WITH -split ',') }
			# Explicit VOK_INSTALL_PROFILE / VOK_WITH is explicit consent; piped irm | iex may be non-interactive.
			$CompArgs += '--yes'
			$PrevEAP = $ErrorActionPreference
			$ErrorActionPreference = 'Continue'
			try {
				& $VokExe @CompArgs
				$CompCode = $LASTEXITCODE
			} finally {
				$ErrorActionPreference = $PrevEAP
			}
			if ($CompCode -ne 0) { Fail "component installation failed for profile=$InstallProfile" }
		}
	} finally {
		if ($null -eq $PrevVersion) { Remove-Item 'Env:@VARIABLES@_VERSION' -ErrorAction SilentlyContinue }
		else { $env:@VARIABLES@_VERSION = $PrevVersion }
	}
	if ($IsTty -and -not $env:NO_COLOR) {
		Write-Host ([char]0x2713) -ForegroundColor Green -NoNewline
		Write-Host " Vok $Version installed ($VokExe)"
	} else {
		Write-Host "OK Vok $Version installed ($VokExe)"
	}
	if ($PathAdded) { Write-Host "  Added $Bin to user PATH (open a new terminal to use it outside this session)." }
	if (-not $env:NO_NEXT) {
		Write-Host ''
		Write-Host '  The first build downloads the compiler and native tools. See vok component list for sizes.'
		Write-Host '  Next:  vok init hello; cd hello; vok run main.vok'
		Write-Host '     or: vok serve qwen3.5-0.8b'
		Write-Host "  Docs:  https://vok.sh/docs/quickstart"
	}
}
