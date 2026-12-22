# SPDX-License-Identifier: AGPL-3.0-or-later
# Compile le champ « Etape tapis » pour toutes les montres Connect IQ API 5.2 ou plus installées
# dans le SDK (compteurs vélo et GPS de golf ou de randonnée exclus : pas d'activité Tapis de course),
# et fait le zip de la release. Le manifeste du projet n'est pas modifié : la compilation se fait
# dans une copie temporaire qui déclare tous les modèles.
#
#   powershell -File tools\champ_montres.ps1 -Version v0.1.1 [-Sortie dossier] [-Store] [-Beta]
#
# Produit trotalink-champ-<version>-epix2pro47mm.prg (montre essayée) et
# trotalink-champ-<version>-toutes-montres.zip (un .prg par modèle + LISEZMOI.txt).
# -Store : produit aussi trotalink-champ-<version>.iq, le paquet à déposer sur le Connect IQ Store
# (tous les modèles, sans informations de débogage ; voir garmin/stepfield/STORE.md).
# -Beta : même chose avec l'identifiant de l'app bêta du Store (fichiers « -beta »), pour la mettre à jour.
param(
  [Parameter(Mandatory = $true)][string]$Version,
  [string]$Sortie = "$PSScriptRoot\..\garmin\stepfield\bin\release",
  [string]$ApiMin = "5.2.0",
  [string]$Essayees = "epix2pro47mm",
  [switch]$Store,
  [switch]$Beta
)
$ErrorActionPreference = "Stop"
$racine = (Resolve-Path "$PSScriptRoot\..").Path
$sdk = (Get-ChildItem "$env:APPDATA\Garmin\ConnectIQ\Sdks" | Sort-Object Name | Select-Object -Last 1).FullName
$cle = "$env:USERPROFILE\.garmin\developer_key.der"
if (-not (Test-Path $cle)) { throw "clé de développeur absente : $cle" }
# App bêta déposée le 2026-12-17 ; l'identifiant de l'app publique est dans manifest.xml.
$idBeta = "4f1c2b8e9a7d4e6b8c3a5d2e1f0b9c7a"
if ($Beta) { $Version = "$Version-beta" }

# Modèles : API >= ApiMin, montres seulement.
$ids = foreach ($d in Get-ChildItem "$env:APPDATA\Garmin\ConnectIQ\Devices" -Directory) {
  $cj = Join-Path $d.FullName "compiler.json"
  if (-not (Test-Path $cj)) { continue }
  $j = Get-Content $cj -Raw | ConvertFrom-Json
  $v = [version](($j.partNumbers | Select-Object -First 1).connectIQVersion)
  if ($v -ge [version]$ApiMin -and $d.Name -notmatch '^(edge|approach|etrex|gpsmap|oregon|montana|rino)') { $d.Name }
}
$ids = @($ids | Sort-Object)
Write-Host "$($ids.Count) modèles (API >= $ApiMin)"

# Copie de travail qui déclare tous les modèles.
$tmp = Join-Path ([IO.Path]::GetTempPath()) "trotalink-champ-$([guid]::NewGuid().ToString('N'))"
Copy-Item "$racine\garmin\stepfield" $tmp -Recurse
Remove-Item -Recurse -Force "$tmp\bin" -ErrorAction SilentlyContinue
$m = [IO.File]::ReadAllText("$tmp\manifest.xml")
$prod = ($ids | ForEach-Object { "            <iq:product id=`"$_`"/>" }) -join "`n"
$m = [regex]::Replace($m, '(?m)^[ \t]*<iq:product id="[^"]+"/>\r?\n?', '')
$m = $m.Replace('<iq:products>', "<iq:products>`n$prod")
if ($Beta) { $m = [regex]::Replace($m, '(<iq:application id=")[0-9a-f]{32}', "`${1}$idBeta") }
[IO.File]::WriteAllText("$tmp\manifest.xml", $m, (New-Object Text.UTF8Encoding $false))

$prg = "$tmp\prg"; New-Item -ItemType Directory -Force $prg | Out-Null
$echecs = @()
foreach ($id in $ids) {
  # -r : sans informations de débogage (elles contiennent les chemins du PC).
  $o = & "$sdk\bin\monkeyc.bat" -r -f "$tmp\monkey.jungle" -d $id -o "$prg\$id.prg" -y $cle 2>&1 | Out-String
  if ($o -notmatch 'BUILD SUCCESSFUL') { $echecs += $id; Write-Host "ÉCHEC $id" }
}
$ok = @($ids | Where-Object { $echecs -notcontains $_ })
Write-Host "$($ok.Count) / $($ids.Count) compilés"

$lis = @"
Trotalink $Version : champ de données Connect IQ « Etape tapis »

Un fichier .prg par modèle de montre (nom Connect IQ du modèle). Copiez celui de votre montre dans
GARMIN\APPS (montre branchée en USB), débranchez, puis ajoutez le champ à un écran de l'activité
« Tapis de course ». Journal facultatif : créez le fichier vide GARMIN\APPS\LOGS\STEPFIELD.TXT.

Essayé sur le matériel : $($Essayees -replace ',', ', ').
Les autres modèles sont seulement compilés (Connect IQ API $ApiMin ou plus) : le champ a besoin du
Bluetooth pour les applications Connect IQ et de la lecture de l'étape d'entraînement en cours.
Dites-nous si votre montre fonctionne : https://trotalink.com/compatibilite.html

Modèles ($($ok.Count)) :
$($ok -join "`n")
"@
[IO.File]::WriteAllText("$prg\LISEZMOI.txt", $lis, (New-Object Text.UTF8Encoding $false))

New-Item -ItemType Directory -Force $Sortie | Out-Null
$zip = Join-Path $Sortie "trotalink-champ-$Version-toutes-montres.zip"
if (Test-Path $zip) { Remove-Item $zip }
# Seulement les .prg et la notice : le compilateur laisse aussi ses fichiers de travail dans ce dossier.
Compress-Archive -Path "$prg\*.prg", "$prg\LISEZMOI.txt" -DestinationPath $zip
foreach ($e in $Essayees -split ',') {
  if (Test-Path "$prg\$e.prg") { Copy-Item "$prg\$e.prg" (Join-Path $Sortie "trotalink-champ-$Version-$e.prg") -Force }
}
if ($Store) {
  # Paquet du Store : un seul fichier pour tous les modèles du manifeste, signé par la clé de
  # développeur (la même pour toutes les versions : le Store refuse une mise à jour signée autrement).
  $iq = Join-Path $Sortie "trotalink-champ-$Version.iq"
  $o = & "$sdk\bin\monkeyc.bat" -e -r -f "$tmp\monkey.jungle" -o $iq -y $cle 2>&1 | Out-String
  if ($o -notmatch 'BUILD SUCCESSFUL') { Write-Host $o; throw "paquet du Store non produit" }
}
Remove-Item -Recurse -Force $tmp
Get-ChildItem $Sortie -Filter "trotalink-champ-$Version*" | ForEach-Object { "{0}  {1:N0} octets" -f $_.Name, $_.Length }
if ($echecs) { Write-Host "Non compilés : $($echecs -join ', ')" }
