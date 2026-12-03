# Specifiche del protocollo `SAG-GDI RL` (Xerox Phaser 3100MFP)

La **Xerox Phaser 3100MFP** è basata su hardware **Sagem Communications** (condiviso con modelli come Ricoh Aficio SP 1000S / SP 1100S) e utilizza il linguaggio host-based binario **`SAG-GDI RL`** (Run-Length Encoded).

## Struttura dello stream binario

### 1. Intestazione documento (`begin_document`)
| Offset | Dimensione | Valore | Descrizione |
| :--- | :--- | :--- | :--- |
| 0 | 76 byte | `) SAG-GDI RL;0;0;Comment Copyright Sagem Communication 2005. Version 1.0.0.0` | Firma protocollo ASCII |
| 76 | 2 byte | `0x0D 0x0A` | CRLF |
| 78 | 2 byte (BE) | `0x10 0x00` | Comando inizio documento |
| 80 | 2 byte (BE) | `0x02 0x00` | Lunghezza payload |
| 82 | 4 byte (BE) | `0x00 0x00 0x00 0x00` | Riservato |

### 2. Intestazione pagina (`begin_page`)
Struttura little-endian (`<II4H2B3B`, 21 byte):
- `0x000F0011` (`uint32` LE): comando inizio pagina (`0x0011`, lunghezza `0x000F`)
- `MediaPosition` (`uint32` LE): `0` = Auto, `1` = Tray 1, `3` = Manual
- `0x0404` (`uint16` LE): flags risoluzione (600x600 DPI)
- `0x0000` (`uint16` LE): riservato
- `Width` (`uint16` LE): larghezza in pixel (es. A4 = `0x129A` = 4762 px)
- `Height` (`uint16` LE): altezza in pixel (es. A4 = `0x1A7A` = 6778 px)
- `FormatIndex` (`uint8`): `0x00`=A4, `0x01`=Letter, `0x02`=Legal, `0x04`=A5, `0x05`=B5, `0x08`=Monarch, `0x0D`=B6, `0x0E`=A6
- `MediaType` (`uint8`): `0` = Plain/Auto, `3` = Heavyweight
- `NumCopies` (`uint8`): numero di copie (1–255)
- `0x00` (`uint8`): riservato
- `TonerEconomy` (`uint8`): `0` = normale, `1` = Eco Toner

### 3. Blocchi dati raster RLE (`0x0012`)
I pixel monocromatici (1-bit: `0` = bianco, `1` = nero) sono codificati in run-length (RLE) e suddivisi in blocchi da massimo `0xFF` (255) byte:
- Header blocco: `0x0012` (`uint16` LE), `payload_len` (`uint16` LE), `0x0000` (`uint16` LE).
- Ogni run di lunghezza `L` (`1..16383`) e colore `C` (`0` o `1`):
  - Byte 0: `(two_bytes << 7) | (C << 6) | (L % 64)`
  - Byte 1 *(solo se `L >= 64`)*: `L / 64`
- Ogni riga deve sommare esattamente a `Width` pixel (eventuale padding bianco finale).

### 4. Fine pagina e fine documento
- **Fine pagina**: `0x13 0x00 0x00 0x00 0x00 0x00` (6 byte)
- **Fine documento**: `0x14 0x00 0x00 0x00 0x00 0x00` (6 byte)
