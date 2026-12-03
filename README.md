# Xerox Phaser 3100MFP — Modern Drivers (macOS, Linux, Windows)

Driver open-source, filtri CUPS nativi 64-bit e strumenti di configurazione per utilizzare la stampante **Xerox Phaser 3100MFP** su sistemi operativi moderni (**macOS Apple Silicon/Intel**, **Linux x86_64/ARM64/ARMv7** e **Windows 10/11 x64**), sia tramite **USB** sia tramite **print server di rete** (LPD/LPR o AppSocket/JetDirect 9100).

## Perché questo repository?

La **Xerox Phaser 3100MFP** (hardware OEM *Sagem Communications*) è una stampante laser **solo GDI** (priva di supporto PCL e PostScript) basata sul protocollo binario **`SAG-GDI RL`**.  
I driver ufficiali storici sono fermi ad architetture legacy (Mac OS X 32-bit, Linux `i386`, Windows Vista/7) e non sono più disponibili sui portali ufficiali.

Questo progetto fornisce:
- **Filtro CUPS nativo in C (`rastertosag-gdi`)**: port C senza dipendenze esterne del filtro open-source `rastertosag-gdi`, compatibile con macOS Apple Silicon/Intel e qualsiasi architettura Linux, con dithering Floyd-Steinberg per raster 8-bit.
- **File PPD moderni** validati con `cupstestppd` (0 errori, 0 warning) per macOS e Linux.
- **Installer PowerShell per Windows 10/11 x64** che corregge automaticamente il file `lf2mgs64.inf` originale dell'utente e configura la stampante USB o di rete.

## Matrice di compatibilità

| Sistema Operativo | Architettura | Driver / Filtro | USB | Rete (LPD / Socket 9100) | Guida |
| :--- | :--- | :--- | :---: | :---: | :--- |
| **macOS** (12+) | Apple Silicon (`arm64`) & Intel (`x86_64`) | Filtro CUPS nativo C (`rastertosag-gdi`) | ✅ | ✅ | [Guida macOS](docs/MACOS_GUIDE.md) |
| **Linux** (Debian, Ubuntu, Fedora, Arch, ARM/SBC) | `x86_64`, `arm64`, `armv7` | Filtro CUPS nativo C (compilato da sorgente) | ✅ | ✅ | [Guida Linux](docs/LINUX_GUIDE.md) |
| **Windows 10 / 11** | `x64` | Script di patch INF + installer per driver x64 | ✅ | ✅ | [Guida Windows](docs/WINDOWS_GUIDE.md) |

> **Nota sullo scanner**: questo repository gestisce esclusivamente la **stampa**. I print server di rete generici (LPD / Raw 9100) inoltrano solo il traffico di stampa; per utilizzare lo scanner è necessario un collegamento **USB diretto** al computer (o un server *USB-over-IP* dedicato) con software compatibile (es. VueScan su macOS/Linux o la suite originale su Windows).

---

## Quick Start

### macOS (Apple Silicon & Intel)
```bash
git clone https://github.com/<YOUR-USERNAME>/xerox-phaser-3100mfp-drivers.git
cd xerox-phaser-3100mfp-drivers
./macos/install.sh
```
Consulta [docs/MACOS_GUIDE.md](docs/MACOS_GUIDE.md) per la configurazione dettagliata (USB e rete).

### Linux (Desktop, Server & Raspberry Pi)
```bash
git clone https://github.com/<YOUR-USERNAME>/xerox-phaser-3100mfp-drivers.git
cd xerox-phaser-3100mfp-drivers
./linux/install.sh
```
Consulta [docs/LINUX_GUIDE.md](docs/LINUX_GUIDE.md) per prerequisiti, compilazione e condivisione AirPrint.

### Windows 10 / 11 (64-bit)
1. Copia i file del driver originale Xerox x64 nella cartella `windows/driver/` (vedi [windows/driver/README.txt](windows/driver/README.txt)).
2. Fai clic destro su `windows/install.bat` → **Esegui come amministratore**.

Consulta [docs/WINDOWS_GUIDE.md](docs/WINDOWS_GUIDE.md) per tutti i dettagli (inclusa la gestione della verifica firma driver).

---

## Struttura del repository

```text
xerox-phaser-3100mfp-drivers/
├── Makefile                  # Compilazione e installazione (macOS / Linux)
├── LICENSE                   # Licenza GPL-2.0-or-later e note legali
├── src/
│   └── rastertosag-gdi.c     # Filtro CUPS nativo in C (protocollo SAG-GDI RL)
├── macos/
│   ├── filter/rastertosag-gdi
│   ├── ppd/Xerox_Phaser_3100MFP.ppd
│   ├── install.sh
│   └── uninstall.sh
├── linux/
│   ├── ppd/Xerox_Phaser_3100MFP.ppd
│   ├── install.sh
│   └── uninstall.sh
├── windows/
│   ├── driver/README.txt     # Istruzioni per posizionare i file originali Xerox x64
│   ├── install.ps1           # Patch automatica INF + installazione USB/rete
│   └── install.bat
└── docs/
    ├── MACOS_GUIDE.md
    ├── LINUX_GUIDE.md
    ├── WINDOWS_GUIDE.md
    └── PROTOCOL.md
```

---

## Licenza e crediti

- Tutto il codice contenuto in questo repository (`src/rastertosag-gdi.c`, file PPD, script di installazione e documentazione) è rilasciato sotto licenza **GNU General Public License v2.0 o successiva (GPL-2.0-or-later)**.
- Il filtro `rastertosag-gdi.c` è un port in C basato sul filtro Python open-source `rastertosag-gdi` originariamente creato da **palz** (`paalzza@gmail.com`, 2011) e distribuito tramite OpenPrinting / Debian Printing Team sotto licenza GPL.
- Questo repository **non include binari proprietari** di Xerox o Sagem Communications. Tutti i marchi citati (*Xerox*, *Phaser*, *Sagem*, *macOS*, *Windows*, *Linux*) appartengono ai rispettivi proprietari e sono usati al solo scopo di identificare la compatibilità hardware/software.

## Esonero di responsabilità (Disclaimer)

Questo software e la relativa documentazione sono forniti **"COSÌ COME SONO" ("AS IS")**, senza alcuna garanzia esplicita o implicita di funzionamento, idoneità a uno scopo particolare o assenza di difetti.  
L'autore e i contributori **declinano ogni responsabilità** per eventuali danni diretti o indiretti a hardware, stampanti, sistemi operativi, configurazioni di rete o perdita di dati derivanti dall'installazione, modifica o utilizzo di questi file e script. L'utilizzo avviene interamente a proprio rischio e responsabilità.
