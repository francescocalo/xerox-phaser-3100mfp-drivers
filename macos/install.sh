#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
FILTER_SRC="$SCRIPT_DIR/filter/rastertosag-gdi"
PPD_SRC="$SCRIPT_DIR/ppd/Xerox_Phaser_3100MFP.ppd"

FILTER_DIR="/Library/Printers/Xerox/filter"
FILTER_DST="$FILTER_DIR/rastertosag-gdi"
PPD_DIR="/Library/Printers/PPDs/Contents/Resources"
PPD_DST="$PPD_DIR/Xerox_Phaser_3100MFP.ppd"

echo "=== Installazione driver macOS per Xerox Phaser 3100MFP (SAG-GDI) ==="

if [[ ! -f "$FILTER_SRC" ]]; then
    echo "Binario non trovato, compilazione da sorgente..."
    make -C "$REPO_DIR"
fi

echo "1. Installazione del filtro CUPS nativo in $FILTER_DST..."
sudo mkdir -p "$FILTER_DIR"
sudo cp "$FILTER_SRC" "$FILTER_DST"
sudo chown root:wheel "$FILTER_DST"
sudo chmod 0755 "$FILTER_DST"
sudo xattr -cr "$FILTER_DST" 2>/dev/null || true

echo "2. Installazione del file PPD in $PPD_DST..."
sudo mkdir -p "$PPD_DIR"
sudo cp "$PPD_SRC" "$PPD_DST"
sudo chown root:wheel "$PPD_DST"
sudo chmod 0644 "$PPD_DST"
sudo xattr -cr "$PPD_DST" 2>/dev/null || true

echo "3. Verifica PPD con cupstestppd..."
cupstestppd -q "$PPD_DST" && echo "   PPD valido!"

echo ""
echo "4. Configurazione stampante:"
echo "   [1] Stampante di rete (Print Server via LPD o JetDirect 9100)"
echo "   [2] Stampante USB (rilevamento automatico)"
echo "   [3] Salta (configuro manualmente da Impostazioni di Sistema)"
read -r -p "Scelta [1/2/3]: " CHOICE

case "${CHOICE:-3}" in
    1)
        read -r -p "Inserisci l'indirizzo IP del print server (es. 192.168.1.50): " IP_ADDR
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
        echo "Stampante di rete configurata su $URI!"
        ;;
    2)
        USB_URI="$(lpinfo -v 2>/dev/null | awk '/usb:\/\/.*[Xx]erox.*3100/ {print $2; exit}' || true)"
        if [[ -n "$USB_URI" ]]; then
            sudo lpadmin -p Xerox_Phaser_3100MFP -E -v "$USB_URI" -P "$PPD_DST" -D "Xerox Phaser 3100MFP"
            echo "Stampante USB configurata su $USB_URI!"
        else
            echo "Nessuna Xerox Phaser 3100MFP rilevata via USB. Collegala e riprova o aggiungila da Impostazioni di Sistema."
        fi
        ;;
    *)
        echo "Driver installato! Puoi aggiungere la stampante da Impostazioni di Sistema > Stampanti e scanner"
        echo "selezionando come PPD: $PPD_DST"
        ;;
esac

echo ""
echo "=== Installazione completata! ==="
