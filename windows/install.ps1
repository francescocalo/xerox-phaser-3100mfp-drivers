<#
.SYNOPSIS
    Patches lf2mgs64.inf and installs the Xerox Phaser 3100MFP x64 driver on Windows 10/11 (USB or Network).
.DESCRIPTION
    Must be run as Administrator.
    Place the original Xerox Phaser 3100MFP x64 driver files inside windows\driver\ first.
    See docs\WINDOWS_GUIDE.md for details.
#>

#Requires -RunAsAdministrator

$ErrorActionPreference = "Stop"
$ScriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$DriverDir  = Join-Path $ScriptDir "driver"
$InfOrig    = Join-Path $DriverDir "lf2mgs64.inf"
$InfFixed   = Join-Path $DriverDir "lf2mgs64_win10_11.inf"
$DriverName = "Xerox Phaser 3100MFP"

Write-Host "=== Installazione driver Windows x64 per Xerox Phaser 3100MFP ===" -ForegroundColor Cyan

if (-not (Test-Path $InfOrig)) {
    Write-Error @"
File 'lf2mgs64.inf' non trovato in '$DriverDir'.
Estrai prima i file del driver originale Xerox Phaser 3100MFP x64 nella cartella windows\driver\
(vedi windows\driver\README.txt e docs\WINDOWS_GUIDE.md).
"@
    exit 1
}

Write-Host "1. Generazione automatica di lf2mgs64_win10_11.inf (rimozione '!' spurio alla riga 1)..."
$rawText = [System.IO.File]::ReadAllText($InfOrig, [System.Text.Encoding]::Default)
if ($rawText.StartsWith("!")) {
    $rawText = $rawText -replace "^!\r?\n", ""
}
$rawText = $rawText -replace "CatalogFile=LF2MGS64\.cat", "; CatalogFile=LF2MGS64.cat (disabled for Win10/11 unsigned install)"
[System.IO.File]::WriteAllText($InfFixed, $rawText, [System.Text.Encoding]::Default)

Write-Host "2. Aggiunta del pacchetto driver allo store di Windows..."
$infToUse = $InfFixed
$pnpResult = & pnputil.exe /add-driver $InfFixed /install 2>&1
if ($LASTEXITCODE -ne 0) {
    Write-Warning "Installazione con lf2mgs64_win10_11.inf non riuscita (codice $LASTEXITCODE). Provo con lf2mgs64.inf originale..."
    $infToUse = $InfOrig
    $pnpResult = & pnputil.exe /add-driver $InfOrig /install 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Host $pnpResult
        Write-Error @"
Impossibile installare il driver nello store di Windows.
Su Windows 10/11 e' necessario disabilitare temporaneamente la 'Verifica firma driver'
(Impostazioni > Ripristino > Avvio avanzato > Risoluzione dei problemi > Impostazioni di avvio > F7).
Consulta docs\WINDOWS_GUIDE.md per i passaggi dettagliati.
"@
        exit 1
    }
}

Write-Host "3. Registrazione del driver di stampa '$DriverName'..."
Add-PrinterDriver -Name $DriverName -ErrorAction SilentlyContinue
if (-not (Get-PrinterDriver -Name $DriverName -ErrorAction SilentlyContinue)) {
    & rundll32.exe printui.dll,PrintUIEntry /ia /m "$DriverName" /f "$infToUse"
}

Write-Host ""
Write-Host "4. Tipo di collegamento:"
Write-Host "   [1] Rete via Print Server (LPR/LPD o Raw TCP 9100)"
Write-Host "   [2] USB (solo driver; collega il cavo USB al termine)"
$choice = Read-Host "Scelta [1/2]"

if ($choice -eq "1") {
    $ip = Read-Host "Inserisci l'indirizzo IP del print server (es. 192.168.1.50)"
    Write-Host "Protocollo:"
    Write-Host "   [1] LPR / LPD"
    Write-Host "   [2] Raw TCP / Porta 9100"
    $proto = Read-Host "Scelta [1/2]"

    $portName = "IP_${ip}_3100MFP"
    if (-not (Get-PrinterPort -Name $portName -ErrorAction SilentlyContinue)) {
        if ($proto -eq "2") {
            Add-PrinterPort -Name $portName -PrinterHostAddress $ip -PortNumber 9100
        } else {
            $queue = Read-Host "Nome coda LPR (es. lp1, lpt1) [lp1]"
            if ([string]::IsNullOrWhiteSpace($queue)) { $queue = "lp1" }
            Add-PrinterPort -Name $portName -LprHostAddress $ip -LprQueueName $queue -LprByteCounting
        }
    }

    if (Get-Printer -Name $DriverName -ErrorAction SilentlyContinue) {
        Set-Printer -Name $DriverName -PortName $portName -DriverName $DriverName
    } else {
        Add-Printer -Name $DriverName -DriverName $DriverName -PortName $portName
    }
    Write-Host "Stampante di rete '$DriverName' configurata su $ip!" -ForegroundColor Green
} else {
    Write-Host "Driver registrato! Ora collega la Xerox Phaser 3100MFP via USB." -ForegroundColor Green
}

Write-Host ""
Write-Host "=== Installazione completata! ===" -ForegroundColor Cyan
