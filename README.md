# GCodeThumbnail — 0.1.0 (prototipo)

Estensione nativa Windows 10/11 x64 per mostrare il percorso utensile CNC nelle miniature di Esplora file. Non esegue G-code, non modifica i file sorgente, non richiede un programma residente. Proiezione assonometrica, rapidi G0 nascosti, profondità in gradazioni di blu, inquadratura automatica. 

## Limiti

Supporto previsto per G0–G3, modalità assoluta/incrementale, archi, foratura e quarto asse A (rotazione attorno a X, centro Y=Z=0). Nessuna simulazione del materiale, compensazione utensile, macro o sottoprogrammi. La miniatura è indicativa, non è una verifica di sicurezza CNC.

## Build Windows x64

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Il workflow Windows genera il pacchetto da testare. Prima dell'installazione su una macchina di produzione, provare su un PC di test. Non firmato. 
