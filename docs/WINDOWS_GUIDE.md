# Guida Windows 10 / 11 (64-bit) — Xerox Phaser 3100MFP

Questa guida spiega come installare il driver x64 per la **Xerox Phaser 3100MFP** su **Windows 10 e Windows 11**, sia via **USB** sia tramite **print server di rete** (LPR/LPD o Raw TCP 9100).

---

## 1. Preparazione dei file driver originali

Per ragioni di copyright, questo repository **non include** i file binari proprietari Xerox/Sagem.

1. Recupera il pacchetto driver originale Windows x64 per **Xerox Phaser 3100MFP** (dal CD originale o da archivi driver storici, contenente `lf2mgs64.inf`, `gsim.dll`, `lf2gro.dll`, ecc.).
2. Estrai tutti i file nella cartella:
   ```text
   windows\driver\
   ```

> **Patch automatica INF**: il file `lf2mgs64.inf` originale del 2007 contiene un carattere `!` spurio alla riga 1 e un riferimento a un catalogo di firma digitale scaduto (`LF2MGS64.cat`). Lo script `install.ps1` genera automaticamente una copia corretta (`lf2mgs64_win10_11.inf`) senza alterare il file originale.

---

## 2. Disabilitare temporaneamente la verifica firma driver (una sola volta)

Poiché il driver originale risale al 2007, Windows 10/11 richiede di disabilitare temporaneamente la verifica firma driver durante l'installazione:

1. Apri **Impostazioni → Sistema → Ripristino** (su Windows 10: *Aggiornamento e sicurezza → Ripristino*).
2. Alla voce **Avvio avanzato**, clicca **Riavvia ora**.
3. Seleziona: **Risoluzione dei problemi → Opzioni avanzate → Impostazioni di avvio → Riavvia**.
4. Premi il tasto **`7`** (o **`F7`**): *Disabilita imposizione firma driver*.

> Al riavvio successivo la protezione torna attiva automaticamente, mantenendo funzionante il driver già installato.

---

## 3. Installazione automatica

1. Apri la cartella `windows\`.
2. Fai clic destro su **`install.bat`** → **Esegui come amministratore**.
3. Scegli la modalità desiderata:
   - **`[1]` Rete via Print Server**: inserisci l'IP del print server, scegli **LPR/LPD** (con il nome coda del tuo print server, es. `lp1` / `lpt1`) oppure **Raw TCP (porta 9100)**.
   - **`[2]` USB**: registra il driver nello store di Windows, poi collega il cavo USB della stampante.

---

## 4. Installazione manuale da Pannello di Controllo

1. Apri **Pannello di controllo → Dispositivi e stampanti → Aggiungi stampante**.
2. Clicca **La stampante desiderata non è nell'elenco**.
3. Per la rete: scegli **Aggiungi una stampante utilizzando un indirizzo IP o un nome host** → **Dispositivo TCP/IP**, inserisci l'IP e disabilita *Esegui query sulla stampante*. Se usi LPR, seleziona **Personalizzata → Impostazioni → LPR**, inserisci il nome coda e abilita **Conteggio byte LPR**.
4. Alla scelta del driver clicca **Disco driver...**, seleziona `windows\driver\lf2mgs64_win10_11.inf` (o `lf2mgs64.inf`) e scegli **Xerox Phaser 3100MFP**.
