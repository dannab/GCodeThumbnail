# GCodeThumbnail — 0.1.0 (prototipo)

Estensione nativa Windows 10/11 x64 per mostrare il percorso utensile CNC nelle miniature di Esplora file. Non è un visualizzatore interattivo, non esegue G-code e non modifica i file sorgente. Nessuna libreria esterna o servizio residente; Windows gestisce la cache. Implementazione indipendente (non usa codice di SlimFigUI).

## Aspetto

Proiezione assonometrica, fondo chiaro, linee blu con Z più profonda più scura; rapidi G0 esclusi dal disegno e dall'inquadratura. Inquadratura basata sui percorsi di lavoro. Per leggibilità, i G1 esclusivamente verticali sono esclusi quando ci sono altri percorsi di lavoro; vengono mantenuti nei programmi di sola foratura/discesa e per i cicli G81–G83 espliciti. Un file misto con fori programmati solo tramite G1 può quindi perdere alcuni fori in anteprima. I restanti movimenti G1, compresi quelli in aria, non sono distinti dai tagli effettivi. Nessun modello di materiale o utensile. I file grandi vengono campionati senza alterare l'ingombro globale calcolato.

## G-code

- G0/G1, G2/G3 nei piani G17/G18/G19 (IJK, R), eliche, modalità modali; G90/G91, G20/G21, G90.1/G91.1, G92 e G92.1. Supporta anche G10 L20 P0 A... (solo azzeramento/ridefinizione della coordinata A attiva, senza movimento fisico).
- Asse A in gradi: si assume rotazione attorno a X, oppure attorno a Y se nei percorsi di lavoro di un programma rotativo X rimane a zero (tolleranza 0,001 mm) e Y varia di oltre 0,001 mm. Se Y resta a zero e X varia, l'asse di rotazione è X. I rapidi non contribuiscono alla stima. Centro sull'origine trasversale e Z=0 e segno positivo secondo la regola della mano destra. Trasformazione inversa per rappresentare il percorso sul pezzo; interpolazione con passi fino a 6 gradi. Un'origine diversa, oppure un asse A orientato diversamente, richiede un adattamento. L'orientamento Y è una stima geometrica, non una lettura della configurazione CNC. Le lavorazioni ambigue mantengono X.
- G81/G82/G83 assoluti nel piano XY: rappresentazione semplificata dei fori (profondità intera, senza picchiettamento). Le quote R e Z sono richieste all'inizio del ciclo. G98/G99 interpretati per la quota di ritorno.
- Coordinate riferite a un singolo sistema di lavoro: nessuna trasformazione da macchina, nessuna compensazione utensile, nessuna espansione di macro/subprogrammi. G53/G28/G30 ignorati come riposizionamenti, con interruzione del segmento successivo. Lo stato iniziale si assume zero per gli assi non indicati e il primo posizionamento non viene disegnato. G43 viene interpretato senza compensazione lunghezza utensile.
- I comandi G non riconosciuti, più sistemi di lavoro nel file, macro e sottoprogrammi rilevati fanno fallire la miniatura invece di inventare geometria. Alcuni codici M vengono ignorati (non è un interprete completo). Le estensioni di file non garantiscono la compatibilità. G-code di stampa 3D con E non supportato.
- Limiti: 64 MiB input, 150.000 segmenti conservati (campionamento deterministico), 4 milioni di segmenti elaborati, bitmap fino a 512 px. Budget lettura 3 s, parsing 4 s per passata (fino a due passate per individuare l'asse Y) e rendering 3 s (cooperativi; una lettura bloccante non può essere interrotta da questi controlli). Oltre i limiti si restituisce un errore, quindi Explorer mostra l'icona normale. Non usare l'anteprima per verificare la sicurezza del programma CNC.

## Compilazione

Da Visual Studio 2022 (Desktop development with C++, Windows SDK) / terminale PowerShell con CMake:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Il progetto contiene una GitHub Action che compila su Windows, esegue i test e crea l'artefatto ZIP `GCodeThumbnail-Windows-x64`. Il test COM carica la DLL e richiede una bitmap, ma non prova la registrazione in Esplora file. Per il momento sono stati eseguiti soltanto i test portabili del core su Linux; DLL, installer e integrazione Explorer da collaudare su Windows.

## Installazione guidata (consigliata)

Scaricare l'artefatto `GCodeThumbnail-Setup-0.1.0-x64` da GitHub Actions, estrarre l'EXE e avviarlo. La procedura guidata in italiano o inglese richiede i privilegi di amministratore, installa la DLL in Program Files e registra le miniature. Non richiede PowerShell, Visual Studio, connessione Internet o servizi aggiuntivi. Compatibile con Windows 10/11 x64 (non ARM64). Il setup non è firmato digitalmente: Windows potrebbe mostrare un avviso SmartScreen. Distribuire solo il file ottenuto dalla propria build verificata.

Per rimuoverlo: Impostazioni di Windows > App > GCodeThumbnail > Disinstalla. Il setup non cambia il programma predefinito per aprire i G-code. Conserva altri provider rilevati nelle associazioni della macchina e dell'utente di installazione; eventuali configurazioni di altri profili utente possono prevalere. Se la DLL è già in uso, può essere necessario un riavvio. La cache delle miniature non viene cancellata.

## Installazione manuale (alternativa, dopo build Windows riuscita)

Estrarre il pacchetto in una cartella. In una PowerShell **64 bit avviata come amministratore**, dalla cartella estratta:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\install.ps1
```

Lo script copia la DLL in Program Files\GCodeThumbnail e registra solo il provider di miniature per `.nc`, `.tap`, `.ngc`, `.gcode` (nessuna modifica al programma predefinito). Se rileva un altro provider sulle associazioni controllate, salta quell'estensione. Su PowerToys disattivare il relativo thumbnail G-code se lo si vuole sostituire. Non modifica l'isolamento COM. Eventuali policy aziendali possono bloccare le estensioni non firmate. Aprire la cartella `examples` in modalità Icone grandi o molto grandi; assicurarsi che l'opzione di Explorer «Mostra sempre le icone, mai le anteprime» sia disattivata. Se la vecchia miniatura è in cache, pulire Miniature tramite Pulizia disco o Impostazioni di archiviazione; se necessario disconnettersi e rientrare.

Disinstallazione (PowerShell amministratore):

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\uninstall.ps1
```

Lo script elimina le registrazioni del nostro provider e la DLL; non cancella le associazioni di apertura e non svuota automaticamente la cache. Se la DLL è in uso, riavviare e rimuoverla come indicato dallo script. Non installare il prototipo direttamente sulla macchina di produzione senza prima provarlo su un PC di test.

## Test senza modificare Windows

`gct-render.exe examples\01-pocket.nc pocket.bmp` genera una bitmap con lo stesso motore usato dal provider. Può essere usato anche sui file reali prima di installare l'estensione. Il core e il CLI sono compilabili su Linux tramite CMake.

Riferimento Microsoft: https://learn.microsoft.com/en-us/windows/win32/shell/building-thumbnail-providers

