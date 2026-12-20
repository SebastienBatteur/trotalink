# SPDX-License-Identifier: AGPL-3.0-or-later
# Refait les images de partage (site, une par langue, et dépôt GitHub) à partir de tools\partage.html, avec Chrome.
$racine = Split-Path $PSScriptRoot
$chrome = "$env:ProgramFiles\Google\Chrome\Application\chrome.exe"
$page = ([Uri](Join-Path $PSScriptRoot 'partage.html')).AbsoluteUri
# Profil à part : ne touche pas au Chrome de l'utilisateur.
$profil = Join-Path ([IO.Path]::GetTempPath()) 'trotalink-partage'
$images = @(
    @('docs\img\partage.png', 'l=fr', '1200,630'),
    @('docs\img\partage-en.png', 'l=en', '1200,630'),
    @('docs\img\partage-nl.png', 'l=nl', '1200,630'),
    @('docs\img\partage-de.png', 'l=de', '1200,630'),
    @('.github\social-preview.png', 'l=en&f=github', '1280,640')
)
foreach ($i in $images) {
    $sortie = Join-Path $racine $i[0]
    $debut = Get-Date
    $p = Start-Process $chrome -PassThru -WindowStyle Hidden -ArgumentList @(
        '--headless', "--user-data-dir=`"$profil`"", '--allow-file-access-from-files', '--hide-scrollbars', '--force-device-scale-factor=1',
        "--window-size=$($i[2])", "--screenshot=`"$sortie`"", "`"${page}?$($i[1])`"")
    if (-not $p.WaitForExit(60000)) {
        $p.Kill($true)
        throw "$($i[0]) : Chrome ne répond pas"
    }
    if (-not (Test-Path $sortie) -or (Get-Item $sortie).LastWriteTime -lt $debut) {
        throw "$($i[0]) : image non produite (code $($p.ExitCode))"
    }
    "$($i[0]) : $((Get-Item $sortie).Length) octets"
}
