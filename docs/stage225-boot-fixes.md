# Stage 225 – Text boot fallback and loading text

Basis: ReactOS_DE_Stage224.zip. Internal release: `REACTOS DE STAGE 225`.

## Änderungen

1. **dBASE Textmodus bootet ohne zwingendes SHELL32-Bundle**
   - Der Bootloader lädt das optionale SHELL32-Fallback-Bundle nicht mehr bereits beim Start des dBASE-Textmodus.
   - Damit bleibt `Start dBase 2026 Text-Mode 80x25` bootbar, auch wenn das Bundle fehlt oder beschädigt ist.
   - Der GUI-Desktop kann seine Module später bedarfsorientiert laden.

2. **Entpack-Visualisierung erweitert**
   - Unter dem Fortschrittsbalken wird nun ein Statusstring im Format
     ` 54 % Loading ...` angezeigt.
   - Die Darstellung wird sowohl im alten als auch im neuen Boot-Entpackerpfad erzeugt.
   - Im Grafikmodus wird der Statusbereich gezielt neu gezeichnet; im Textmodus wird er unter dem Balken geschrieben.

## Betroffene Dateien

- `src/loader.asm`
- `src/kernel/kernel.asm`
