# EazySmartNC : fabrique le PLC EazyNC avec le cablage de LA machine.
# Builds the EazyNC PLC with THIS machine's wiring.
#
# Le Wizard de CNC12 ecrit le cablage (entrees, sorties, config...) dans des zones
# "; #wizardregion Nom" ... "; #endregion" du acorn_mill_plc.src de chaque machine.
# On reprend TOUTES ces zones dans le PLC de la machine et on les met dans le PLC
# EazyNC : seul le bloc EazyNC est ajoute, le cablage reste celui de l'utilisateur.
#
# Usage : fusion_plc_eazync.ps1 <plc_machine.src> <modele_eazync.src> <sortie.src>
# Code de sortie : 0 = OK, PLC d'origine v5.42.10
#                  2 = OK, mais le PLC n'est pas celui d'origine (prevenir)
#                  1 = echec, rien n'est ecrit
param([string]$Machine, [string]$Modele, [string]$Sortie)

$ErrorActionPreference = 'Stop'
# Empreinte du PLC d'origine CNC12 v5.42.10 (Acorn mill) HORS zones du Wizard
$EMPREINTE = '696ae487457fb83f3ac31f794daa1f22b48ff4797eb29198fbf1e874fc990d15'
$ZONES = @('Date','Drive','Inputs','Outputs','MemoryBits','UsbInput','UsbOutput','Configuration')
$enc = [Text.Encoding]::GetEncoding(28591)

function Lire([string]$p) {
    return ([IO.File]::ReadAllText($p, $enc)) -replace "`r`n", "`n"
}
function SansZones([string]$t) {
    $res = New-Object System.Collections.Generic.List[string]
    $dedans = $false
    foreach ($l in ($t -split "`n")) {
        if ($l.Contains('#wizardregion')) { $dedans = $true; $res.Add($l); continue }
        if ($dedans -and $l.Contains('#endregion')) { $dedans = $false }
        if (-not $dedans) { $res.Add($l) }
    }
    return [string]::Join("`n", $res)
}
function Sha([string]$t) {
    $h = [Security.Cryptography.SHA256]::Create().ComputeHash($enc.GetBytes($t))
    return ([BitConverter]::ToString($h) -replace '-', '').ToLower()
}
function Motif([string]$nom) {
    return '(?s)(; #wizardregion ' + $nom + '[^\n]*\n)(.*?)(; #endregion)'
}

try {
    $tm = Lire $Machine
    $te = Lire $Modele
    foreach ($z in $ZONES) {
        $nm = [regex]::Matches($tm, (Motif $z)).Count
        $ne = [regex]::Matches($te, (Motif $z)).Count
        if ($nm -ne 1 -or $ne -ne 1) {
            Write-Host "Zone du Wizard '$z' introuvable ou en double ($nm / $ne)."
            Write-Host "Wizard region '$z' missing or duplicated ($nm / $ne)."
            exit 1
        }
    }
    $res = $te
    foreach ($z in $ZONES) {
        $contenu = [regex]::Match($tm, (Motif $z)).Groups[2].Value
        $m = [regex]::Match($res, (Motif $z))
        $g = $m.Groups[2]
        $res = $res.Substring(0, $g.Index) + $contenu + $res.Substring($g.Index + $g.Length)
    }
    # controle : le cablage du resultat = celui de la machine, le reste = EazyNC
    foreach ($z in $ZONES) {
        $a = [regex]::Match($tm, (Motif $z)).Groups[2].Value
        $b = [regex]::Match($res, (Motif $z)).Groups[2].Value
        if ($a -ne $b) { Write-Host "Controle de la zone '$z' rate."; exit 1 }
    }
    if ((SansZones $res) -ne (SansZones $te)) { Write-Host "Controle du bloc EazyNC rate."; exit 1 }

    [IO.File]::WriteAllText($Sortie, ($res -replace "`n", "`r`n"), $enc)
    Write-Host "Cablage de la machine repris (entrees, sorties, config) / machine wiring kept."
    if ((Sha (SansZones $tm)) -ne $EMPREINTE) { exit 2 }
    exit 0
} catch {
    Write-Host "Erreur : $($_.Exception.Message)"
    exit 1
}
