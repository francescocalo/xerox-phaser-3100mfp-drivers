# Guida macOS — Xerox Phaser 3100MFP (Apple Silicon & Intel)

Questa guida spiega come installare e configurare il driver CUPS nativo 64-bit (`arm64` + `x86_64`) per la **Xerox Phaser 3100MFP** su macOS moderno, sia via **USB** sia tramite **print server di rete**.

---

## 1. Installazione automatica

Apri il **Terminale** nella cartella del repository ed esegui:

```bash
./macos/install.sh
```

Lo script:
1. Copia il filtro nativo in `/Library/Printers/Xerox/filter/rastertosag-gdi` con i permessi richiesti da CUPS (`root:wheel`, `0755`) e rimuove eventuali attributi di quarantena.
2. Copia il PPD in `/Library/Printers/PPDs/Contents/Resources/Xerox_Phaser_3100MFP.ppd`.
3. Valida il PPD con `cupstestppd`.
4. Permette di configurare subito una stampante **di rete (LPD o JetDirect 9100)** oppure **USB**.

> **Ricompilazione da sorgente**: se hai gli Xcode Command Line Tools installati, puoi ricompilare il binario universale con `make`.

---

## 2. Configurazione manuale via Rete (Print Server Ethernet/Wi-Fi)

1. Apri **Impostazioni di Sistema → Stampanti e scanner → Aggiungi stampante, scanner o fax...**
2. Clicca sull'icona **IP** (in alto).
3. Compila i campi:
   - **Indirizzo**: l'indirizzo IP del tuo print server (es. `192.168.1.50`).
   - **Protocollo**:
     - **`Line Printer Daemon - LPD`** (richiede il nome coda del print server, spesso `lp1`, `lpt1` o il *Port Name* visibile nella pagina web del print server).
     - oppure **`HP JetDirect - Socket`** (usa la porta TCP `9100`, non richiede nome coda).
   - **Nome**: `Xerox Phaser 3100MFP`
   - **Usa**: scegli **`Altro...`** e seleziona:
     ```text
     /Library/Printers/PPDs/Contents/Resources/Xerox_Phaser_3100MFP.ppd
     ```
4. Clicca **Aggiungi**.

---

## 3. Configurazione manuale via USB

1. Collega e accendi la stampante via USB.
2. Apri **Impostazioni di Sistema → Stampanti e scanner → Aggiungi stampante...**
3. Seleziona **Xerox Phaser 3100MFP**.
4. In **Usa:** scegli **`Altro...`** e seleziona `/Library/Printers/PPDs/Contents/Resources/Xerox_Phaser_3100MFP.ppd`.

---

## 4. Opzioni di stampa supportate

- **Formati carta**: A4, A5, A6, US Letter, US Legal, B5 (JIS), B6 (JIS), Monarch Envelope
- **Risoluzione**: 600 DPI (con dithering Floyd-Steinberg automatico per immagini e sfumature)
- **Alimentazione**: Auto Select, Tray 1, Manual Feed
- **Tipo carta**: Plain Paper, Heavyweight
- **Risparmio toner**: `EcoTonerMode` (Off / On)

---

## 5. Risoluzione dei problemi

- **Errore "Filter failed"**:
  Verifica proprietario e permessi del filtro:
  ```bash
  ls -la /Library/Printers/Xerox/filter/rastertosag-gdi
  # Atteso: -rwxr-xr-x  root  wheel
  ```
- **Controllare i log CUPS**:
  ```bash
  cupsctl --debug-logging
  tail -n 80 /var/log/cups/error_log
  ```
- **Disinstallazione**:
  ```bash
  ./macos/uninstall.sh
  ```
