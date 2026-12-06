# Strada 32

Progetto sorgente di una mod per **Satisfactory 1.2.5.2 (CL#523335)** e **Satisfactory Mod Loader 3.12.1**. I modelli FBX, le texture e le icone sono inclusi.

## Pezzi

La strada occupa quattro fondazioni in larghezza: due corsie da 15 m separate da una striscia bianca tratteggiata e bordi da 1 m con **marciapiedi rialzati di 18 cm**.

Il traguardo **Strada 32** è configurato per il livello 2 dell'HUB (100 calcestruzzo). Dopo averlo sbloccato, apri il Costruttore e seleziona **Nuova strada** nella colonna a sinistra.

**Marciapiedi rialzati**: dieci prefabbricati che si agganciano alle estremità. Per raccordare un pezzo, punta a un'estremità e usa la rotella per scegliere l'attacco.

| Pezzi | Misure |
|---|---|
| Due rettilinei | 16 m e 32 m |
| Quattro curve | 45° e 90° in entrambi i sensi, raggio di 48 m al centro |
| Due rampe | 32 m di sviluppo e 4 m di dislivello, con estremità orizzontali |
| Due incroci | A T e a quattro vie |

**Varianti flessibili**: cinque strade a spline: asfalto fine, granulare e chiaro, **lampioni** e **piloni**. Si parte da un raccordo o da una superficie piana; dopo il primo clic punta alla quota di uscita, regola l'orientamento con la rotella quando l'estremità è libera e conferma con il secondo clic. Ogni posa richiede almeno 8 m in orizzontale, consente fino a 500 m tra le estremità, raggio minimo di 24 m al centro e pendenza massima del 20%. La modalità di costruzione sceglie lo spessore della soletta: **1, 2 o 4 m**. Infinite Zoop può restare installato, ma la posa flessibile usa la propria anteprima e il proprio aggancio.

- **Lampioni**: a coppie sui bordi, a intervalli fino a circa 32 m, con pali da 9,5 m. Si accendono solo di notte, seguendo il ciclo del gioco.
- **Piloni**: a intervalli fino a circa 40 m. Dalla 0.3.3 le colonne **scendono fino al terreno** (fino a 300 m) e hanno un plinto alla base. Il terreno viene misurato dall'anteprima al momento della posa e salvato con il tratto, così server e giocatori vedono le stesse colonne. Dove la strada poggia già sul terreno o attraversa un pendio la colonna non viene messa; la vegetazione viene ignorata; se sotto non c'è terreno entro 300 m la colonna resta fissa a 12 m.

Dalla 0.3.3 la mod contiene solo questi pezzi: gli undici pezzi originali senza marciapiede, la prima Strada flessibile e la variante con segnaletica sono stati tolti.

## Compilazione

1. Prepara lo [Starter Project SML v3.12.1](https://github.com/satisfactorymodding/SatisfactoryModLoader/tree/v3.12.1) con [Unreal Engine CSS 5.6.1 e Wwise](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/dependencies.html). Per la build di riferimento, la revisione minima dell'editor indicata è `5.6.1-css-87`.
2. Estrai la cartella `Strada32` in `Mods` nello Starter Project. Al termine deve esistere `Mods/Strada32/Strada32.uplugin`. Compila il target `FactoryEditor` in configurazione `Win64 Development`.
3. Esegui `Tools/import_into_unreal.py` con Python nell'editor CSS aperto sullo Starter Project. Il comando è disponibile in **File → Execute Python Script**. Lo script genera materiali, mesh, Blueprint, ricette e traguardo, e cancella gli asset dei pezzi tolti.
4. Genera il pacchetto con [Alpakit](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html) per i target Windows e WindowsServer, poi prova i pezzi in un salvataggio di test.

Se modifichi larghezza o geometria, rigenera i FBX e i metadati insieme eseguendo `Tools/export_roads.py` in Blender 5.2. I prefabbricati rialzati sono ricavati dalle forme di `Roads.json`, che resta quindi tra i sorgenti. Lo script Unreal riusa le risorse che trova già importate: per applicare nuove geometrie, reimporta le relative mesh nel progetto prima di rieseguire lo script.
