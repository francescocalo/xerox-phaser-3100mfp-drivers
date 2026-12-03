#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
SRC="$REPO_DIR/src/rastertosag-gdi.c"
PPD_SRC="$SCRIPT_DIR/ppd/Xerox_Phaser_3100MFP.ppd"

FILTER_DIR="/usr/lib/cups/filter"
FILTER_DST="$FILTER_DIR/rastertosag-gdi"
PPD_DIR="/usr/share/cups/model"
PPD_DST="$PPD_DIR/Xerox_Phaser_3100MFP.ppd"

echo "=== Installazione driver Linux per Xerox Phaser 3100MFP (SAG-GDI) ==="

if ! command -v cc >/dev/null 2>&1; then
    echo "ERRORE: Compilatore C (gcc/cc) non trovato."
    echo "Installa build-essential (Debian/Ubuntu) o gcc (Fedora/Arch) e riprova."
    exit 1
fi

echo "1. Compilazione nativa di rastertosag-gdi ($(uname -m))..."
mkdir -p "$SCRIPT_DIR/filter"
cc -O2 -Wall -Wextra "$SRC" -o "$SCRIPT_DIR/filter/rastertosag-gdi"

echo "2. Installazione del filtro CUPS in $FILTER_DST..."
sudo mkdir -p "$FILTER_DIR"
sudo install -m 0755 -o root -g root "$SCRIPT_DIR/filter/rastertosag-gdi" "$FILTER_DST"

echo "3. Installazione del file PPD in $PPD_DST..."
sudo mkdir -p "$PPD_DIR"
sudo install -m 0644 -o root -g root "$PPD_SRC" "$PPD_DST"

if command -v cupstestppd >/dev/null 2>&1; then
    echo "4. Verifica PPD con cupstestppd..."
    cupstestppd -q "$PPD_DST" && echo "   PPD valido!"
fi

echo ""
echo "5. Configurazione stampante:"
echo "   [1] Stampante di rete (Print Server via LPD o JetDirect 9100)"
echo "   [2] Stampante USB (rilevamento automatico)"
echo "   [3] Salta (configuro da http://localhost:631)"
read -r -p "Scelta [1/2/3]: " CHOICE

case "${CHOICE:-3}" in
    1)
        read -r -p "Indirizzo IP del print server (es. 192.168.1.50): " IP_ADDR
        echo "Protocollo:"
        echo "  [1] LPD (Line Printer Daemon)"
        echo "  [2] HP JetDirect - Socket (porta 9100)"
        read -r -p "Scelta [1/2]: " PROTO
        if [[ "${PROTO:-1}" == "2" ]]; then
            URI="socket://${IP_ADDR}:9100"
        else
            read -r -p "Nome coda LPD (es. lp1, lpt1) [lp1]: " QUEUE
            QUEUE="${QUEUE:-lp1}"
            URI="lpd://${IP_ADDR}/${QUEUE}"
        fi
        sudo lpadmin -p Xerox_Phaser_3100MFP -E -v "$URI" -P "$PPD_DST" -D "Xerox Phaser 3100MFP"
        echo "Stampante configurata su $URI!"
        ;;
    2)
        USB_URI="$(sudo lpinfo -v 2>/dev/null | awk '/usb:\/\/.*[Xx]erox.*3100/ {print $2; exit}' || true)"
        if [[ -n "$USB_URI" ]]; then
            sudo lpadmin -p Xerox_Phaser_3100MFP -E -v "$USB_URI" -P "$PPD_DST" -D "Xerox Phaser 3100MFP"
            echo "Stampante USB configurata su $USB_URI!"
        else
            echo "Nessuna Xerox Phaser 3100MFP rilevata via USB."
        fi
        ;;
    *)
        echo "Driver installato! Aggiungi la stampante da http://localhost:631 scegliendo:"
        echo "  $PPD_DST"
        ;;
esac

echo ""
echo "=== Installazione completata! ==="
