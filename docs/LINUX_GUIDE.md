# Guida Linux & Raspberry Pi — Xerox Phaser 3100MFP

Il driver open-source in `src/rastertosag-gdi.c` elimina completamente la dipendenza dai vecchi binari Xerox a 32-bit (`i386`) e compila nativamente su qualsiasi distribuzione Linux (`x86_64`, `arm64`, `armv7` / Raspberry Pi).

---

## 1. Prerequisiti

Assicurati di avere CUPS e un compilatore C (`gcc`):

- **Debian / Ubuntu / Raspberry Pi OS**:
  ```bash
  sudo apt update
  sudo apt install -y cups build-essential
  ```
- **Fedora / RHEL**:
  ```bash
  sudo dnf install -y cups gcc
  ```
- **Arch Linux**:
  ```bash
  sudo pacman -S --needed cups gcc
  ```

---

## 2. Installazione

Dalla root del repository:

```bash
./linux/install.sh
```

Lo script compila `src/rastertosag-gdi.c`, installa:
- il filtro in `/usr/lib/cups/filter/rastertosag-gdi`
- il PPD in `/usr/share/cups/model/Xerox_Phaser_3100MFP.ppd`

e ti guida nella configurazione della stampante **via rete (LPD / JetDirect 9100)** o **USB**.

---

## 3. Configurazione manuale da interfaccia web CUPS

1. Apri `http://localhost:631` nel browser.
2. Vai su **Administration → Add Printer**.
3. Scegli la stampante USB rilevata oppure **LPD/LPR Host or Printer** (`lpd://<IP>/lp1`) / **AppSocket/HP JetDirect** (`socket://<IP>:9100`).
4. Alla scelta del driver clicca **Or Provide a PPD File** e seleziona:
   ```text
   /usr/share/cups/model/Xerox_Phaser_3100MFP.ppd
   ```

---

## 4. Bonus: Trasformare un Raspberry Pi in un Print Server AirPrint

Se colleghi la Xerox Phaser 3100MFP via USB a un Raspberry Pi con questo driver:

```bash
sudo apt install -y avahi-daemon
sudo cupsctl --remote-admin --remote-any --share-printers
sudo lpadmin -p Xerox_Phaser_3100MFP -o printer-is-shared=true
sudo systemctl restart cups avahi-daemon
```

La stampante apparirà automaticamente come stampante **AirPrint** su iPhone, iPad, Mac e Android nella stessa rete Wi-Fi!

---

## 5. Disinstallazione

```bash
./linux/uninstall.sh
```
