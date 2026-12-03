#!/bin/bash
set -euo pipefail

echo "=== Rimozione driver Linux per Xerox Phaser 3100MFP ==="
sudo lpadmin -x Xerox_Phaser_3100MFP 2>/dev/null || true
sudo rm -f /usr/lib/cups/filter/rastertosag-gdi
sudo rm -f /usr/share/cups/model/Xerox_Phaser_3100MFP.ppd
echo "Rimozione completata."
