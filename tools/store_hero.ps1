# SPDX-License-Identifier: AGPL-3.0-or-later
# Images « hero » du Connect IQ Store (1440 × 720), d'après tools\store_hero.html, avec Chrome.
#   pwsh -File tools\store_hero.ps1 [-Langues nl,de] [-Sortie dossier]
param(
    [string[]]$Langues = @('fr', 'en', 'nl', 'de'),
    [string]$Sortie = "$PSScriptRoot\..\garmin\stepfield\bin\release"
)
$chrome = "$env:ProgramFiles\Google\Chrome\Application\chrome.exe"
$page = ([Uri](Join-Path $PSScriptRoot 'store_hero.html')).AbsoluteUri
# Profil à part : ne touche pas au Chrome de l'utilisateur.
$profil = Join-Path ([IO.Path]::GetTempPath()) 'trotalink-partage'
New-Item -ItemType Directory -Force $Sortie | Out-Null
# « -Langues nl,de » avec pwsh -File arrive en une seule chaîne : on découpe aux virgules.
$Langues = @($Langues | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
foreach ($l in $Langues) {
    $f = Join-Path (Resolve-Path $Sortie) "trotalink-store-hero-$l.png"
    $debut = Get-Date
    $p = Start-Process $chrome -PassThru -WindowStyle Hidden -ArgumentList @(
        '--headless', "--user-data-dir=`"$profil`"", '--allow-file-access-from-files', '--hide-scrollbars', '--force-device-scale-factor=1',
        '--window-size=1440,720', "--screenshot=`"$f`"", "`"${page}?l=$l`"")
    if (-not $p.WaitForExit(60000)) {
        $p.Kill($true)
        throw "$l : Chrome ne répond pas"
    }
    if (-not (Test-Path $f) -or (Get-Item $f).LastWriteTime -lt $debut) { throw "$l : image non produite (code $($p.ExitCode))" }
    "$f : $((Get-Item $f).Length) octets"
}
