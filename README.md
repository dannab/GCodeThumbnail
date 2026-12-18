# CNC Thumbnails

**Fast, native file thumbnails for CNC toolpaths and 3D meshes in Windows File Explorer.**

Built for CNC workshops, makers, sculptors and anyone who needs to recognise machining programs and 3D models without opening a CAD/CAM application.

**Current beta: v0.2.0 — Windows 10 / 11 x64**

[Download Windows installer (ZIP)](https://github.com/dannab/GCodeThumbnail/actions/runs/50324612274/artifacts/17238414890) · [Verified build](https://github.com/dannab/GCodeThumbnail/actions/runs/50324612274) · [Report an issue](https://github.com/dannab/GCodeThumbnail/issues)

> This is a GitHub Actions beta artifact. Sign in to GitHub to download; the artifact expires on 18 March 2027. The installer is unsigned and may trigger Windows SmartScreen. A permanent public release has not yet been published.

## Upcoming beta v0.2.1

The installer now asks before replacing an existing thumbnail handler, separately for each conflicting extension. No is the default. On approval, it saves the previous registration and restores it on uninstall if CNC Thumbnails still owns the value. Shared ProgIDs are deliberately left untouched if replacement could affect another extension. Machine and current installing user's registrations are checked; other user profiles or applications that re-register their handlers may need separate attention. Default opening associations are never changed. Silent installation preserves existing providers unless explicitly given `/FORCETHUMBNAILS=1`. The current verified download above remains v0.2.0 until the new build is validated.

## Features

| File formats | Thumbnail |
| --- | --- |
| NC, TAP, NGC, GCODE | CNC toolpath, including supported rotary A-axis moves; rapid moves hidden, depth-coloured cutting paths |
| STL (binary and ASCII) | Shaded 3D geometry |
| OBJ | Shaded 3D geometry, without external textures or materials |

- Three independent native C++ thumbnail providers, one installer.
- Automatic framing and an axonometric view.
- Direct CPU rendering with a depth buffer for meshes: no decimation, textures, highlighted edges or GPU requirement.
- Automatic view selection using triangle density, with a visible-detail fallback for ambiguous reliefs.
- Windows thumbnail caching; no resident application, service, network access or changes to the input files.
- Select G-code, STL and OBJ independently during installation.

## Installation

1. Download and extract the installer ZIP linked above.
2. Run `CNC-Thumbnails-Setup-0.2.0-x64.exe` and choose English or Italian.
3. Select the formats to enable and complete the wizard (administrator rights required).
4. Open File Explorer and choose Large or Extra large icons.

The installer preserves other thumbnail handlers it detects and does not change default file-opening applications. If a format already has a thumbnail provider, that association may be skipped. Make sure Explorer is configured to show thumbnails, not just icons. If stale thumbnails persist, clear the Windows thumbnail cache or sign out and back in. Uninstall from Settings > Apps > CNC Thumbnails.

## Performance

Measured on 18 December 2026 on the Windows GitHub Actions runner, rendering a synthetic planar binary STL already in memory to 256 px. Density mode is used by the installed mesh providers.

| Triangles | Detail mode | Density mode |
| ---: | ---: | ---: |
| 10,082 | 3.1 ms | 3.4 ms |
| 100,352 | 24 ms | 26 ms |
| 999,698 | 226 ms | 247 ms |
| 2,000,000 | 449 ms | 491 ms |

These figures exclude disk I/O, Explorer integration and concurrent thumbnail requests. Real scans, OBJ parsing, hardware and model complexity can change the results.

## Verification and limitations

The linked beta build passed all five automated core/COM tests, the mesh benchmark, and installer tests covering registration of all three providers, preservation of a conflicting handler, component selection and uninstallation. Broader real-world testing on Windows is still needed.

This is a recognition aid, not a CNC simulator or toolpath safety validator. Rotary orientation and mesh front selection are heuristics. Unsupported commands, file sizes or resource limits can prevent a thumbnail. OBJ support is geometry-only (triangles and convex polygons). See the Italian technical documentation below and [mesh implementation notes](docs/MESH.md) for precise limits.

## Feedback

Please use [Issues](https://github.com/dannab/GCodeThumbnail/issues) for bug reports. Include Windows version, file format, approximate file size/triangle count, expected and actual thumbnail, and a non-confidential example if possible. Do not upload proprietary customer models without permission.

## License status

The repository is publicly visible, but an explicit software license has not yet been selected. No open-source or redistribution permission is implied by public visibility.

---

## Documentazione italiana

**Novita v0.2.1 (in collaudo):** il setup chiede per ciascuna estensione in conflitto se sostituire il gestore esistente. No e la scelta predefinita. Se si accetta, conserva la registrazione precedente e la ripristina alla disinstallazione, salvo modifiche successive di altre applicazioni. Non sostituisce ProgID condivisi con altre estensioni. Non modifica il programma di apertura. Il download verificato resta v0.2.0 fino alla verifica della nuova build.

**CNC Thumbnails v0.2.0 (beta)** — Miniature native per G-code, STL e OBJ in Esplora file. [Scarica il pacchetto di prova](https://github.com/dannab/GCodeThumbnail/actions/runs/50324612274/artifacts/17238414890).

Tre estensioni native Windows 10/11 x64 per mostrare nelle miniature di Esplora file il percorso utensile CNC e i modelli STL/OBJ. Un solo setup, DLL indipendenti. Non è un visualizzatore interattivo, non esegue G-code e non modifica i file sorgente. Nessuna libreria esterna o servizio residente; Windows gestisce la cache. Implementazione indipendente (non usa codice di SlimFigUI).

## Aspetto G-code

Proiezione assonometrica, fondo chiaro, linee blu con Z più profonda più scura; rapidi G0 esclusi dal disegno e dall'inquadratura. Inquadratura basata sui percorsi di lavoro. Per leggibilità, i G1 esclusivamente verticali sono esclusi quando ci sono altri percorsi di lavoro; vengono mantenuti nei programmi di sola foratura/discesa e per i cicli G81–G83 espliciti. Un file misto con fori programmati solo tramite G1 può quindi perdere alcuni fori in anteprima. I restanti movimenti G1, compresi quelli in aria, non sono distinti dai tagli effettivi. Nessun modello di materiale o utensile. I file grandi vengono campionati senza alterare l'ingombro globale calcolato.

## G-code

- G0/G1, G2/G3 nei piani G17/G18/G19 (IJK, R), eliche, modalità modali; G90/G91, G20/G21, G90.1/G91.1, G92 e G92.1. Supporta anche G10 L20 P0 A... (solo azzeramento/ridefinizione della coordinata A attiva, senza movimento fisico).
- Asse A in gradi: si assume rotazione attorno a X, oppure attorno a Y se nei percorsi di lavoro di un programma rotativo X rimane a zero (tolleranza 0,001 mm) e Y varia di oltre 0,001 mm. Se Y resta a zero e X varia, l'asse di rotazione è X. I rapidi non contribuiscono alla stima. Centro sull'origine trasversale e Z=0 e segno positivo secondo la regola della mano destra. Trasformazione inversa per rappresentare il percorso sul pezzo; interpolazione con passi fino a 6 gradi. Un'origine diversa, oppure un asse A orientato diversamente, richiede un adattamento. L'orientamento Y è una stima geometrica, non una lettura della configurazione CNC. Le lavorazioni ambigue mantengono X.
- G81/G82/G83 assoluti nel piano XY: rappresentazione semplificata dei fori (profondità intera, senza picchiettamento). Le quote R e Z sono richieste all'inizio del ciclo. G98/G99 interpretati per la quota di ritorno.
- Coordinate riferite a un singolo sistema di lavoro: nessuna trasformazione da macchina, nessuna compensazione utensile, nessuna espansione di macro/subprogrammi. G53/G28/G30 ignorati come riposizionamenti, con interruzione del segmento successivo. Lo stato iniziale si assume zero per gli assi non indicati e il primo posizionamento non viene disegnato. G43 viene interpretato senza compensazione lunghezza utensile.
- I comandi G non riconosciuti, più sistemi di lavoro nel file, macro e sottoprogrammi rilevati fanno fallire la miniatura invece di inventare geometria. Alcuni codici M vengono ignorati (non è un interprete completo). Le estensioni di file non garantiscono la compatibilità. G-code di stampa 3D con E non supportato.
- Limiti: 64 MiB input, 150.000 segmenti conservati (campionamento deterministico), 4 milioni di segmenti elaborati, bitmap fino a 512 px. Budget lettura 3 s, parsing 4 s per passata (fino a due passate per individuare l'asse Y) e rendering 3 s (cooperativi; una lettura bloccante non può essere interrotta da questi controlli). Oltre i limiti si restituisce un errore, quindi Explorer mostra l'icona normale. Non usare l'anteprima per verificare la sicurezza del programma CNC.

## STL e OBJ

Rendering diretto CPU senza decimazione, texture, contorni o GPU. Materiale avorio, proiezione assonometrica, Z-buffer, vista a due lati. La selezione automatica della vista usa la densità dei triangoli, con confronto del dettaglio visibile come fallback sui bassorilievi ambigui. Il criterio è euristico: non garantisce il fronte artistico. STL ASCII/binario, OBJ triangoli e poligoni convessi; texture e materiali ignorati. Limiti sperimentali: 256 MiB, 5 milioni di triangoli, 512 px, budget rendering 8 s. Vedi docs/MESH.md.

## Compilazione

Da Visual Studio 2022 (Desktop development with C++, Windows SDK) / terminale PowerShell con CMake:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

La build beta del 18 dicembre 2026 ha superato i cinque test core/COM, il benchmark mesh e i test di installazione, disinstallazione, selezione componenti e rispetto delle associazioni esistenti. Rimane il collaudo su altri PC Windows.

## Installazione guidata (consigliata)

Scaricare l'artefatto `CNC-Thumbnails-Setup-0.2.0-x64` da GitHub Actions, estrarre l'EXE e avviarlo. Installazione guidata in italiano o inglese; selezione G-code, STL e OBJ (tutti selezionati per impostazione iniziale). Richiede privilegi di amministratore, non richiede PowerShell, Visual Studio, connessione Internet o servizi aggiuntivi. Compatibile con Windows 10/11 x64. Il setup non è firmato digitalmente: Windows potrebbe mostrare un avviso SmartScreen. Usare il setup ottenuto dalla build verificata. Una licenza di distribuzione non è ancora stata scelta.

Per rimuoverlo: Impostazioni di Windows > App > CNC Thumbnails > Disinstalla. Il setup mantiene la cartella Program Files\GCodeThumbnail e il CLSID G-code precedente, non cambia i programmi predefiniti e conserva eventuali altri gestori di miniature rilevati. Se STL/OBJ sono già gestiti da un altro provider, le relative associazioni vengono saltate; eventuali configurazioni di altri profili possono prevalere. Per cambiare la selezione di componenti di una installazione precedente, disinstallare prima e reinstallare. Se la DLL è in uso può essere necessario un riavvio. La cache non viene cancellata automaticamente.

## Installazione manuale legacy (solo G-code da sorgenti)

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

`mesh-render.exe input.stl output.bmp --density` (anche OBJ) genera una miniatura con la modalità usata dalle DLL. Senza `--density` usa il confronto del dettaglio.

`gct-render.exe examples\01-pocket.nc pocket.bmp` genera una bitmap con lo stesso motore usato dal provider. Può essere usato anche sui file reali prima di installare l'estensione. Il core e il CLI sono compilabili su Linux tramite CMake.

Riferimento Microsoft: https://learn.microsoft.com/en-us/windows/win32/shell/building-thumbnail-providers

