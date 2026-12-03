#!/bin/bash
set -euo pipefail

echo "=== Rimozione driver macOS per Xerox Phaser 3100MFP ==="
sudo lpadmin -x Xerox_Phaser_3100MFP 2>/dev/null || true
sudo rm -f /Library/Printers/Xerox/filter/rastertosag-gdi
sudo rm -f /Library/Printers/PPDs/Contents/Resources/Xerox_Phaser_3100MFP.ppd
echo "Rimozione completata."
