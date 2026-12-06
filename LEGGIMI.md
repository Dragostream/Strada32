# Strada 32

Progetto sorgente di una mod per **Satisfactory 1.2.5.2 (CL#523335)** e **Satisfactory Mod Loader 3.12.1**. I modelli FBX, le texture e le icone sono inclusi.

## Moduli

La strada occupa quattro fondazioni in larghezza. I bordi sono a filo con le due corsie da 15 m, separate da una sola striscia bianca tratteggiata.

| Pezzi | Misure |
|---|---|
| Due rettilinei | 16 m e 32 m |
| Quattro curve | 45° e 90° in entrambi i sensi, raggio di 48 m al centro |
| Due rampe | 32 m di sviluppo e 4 m di dislivello, con estremità orizzontali |
| Due incroci | A T e a quattro vie |
| Strada flessibile | Due corsie, rettilinei e curve a raggio variabile, anche in salita o in discesa |

Il traguardo **Strada 32** è configurato per il livello 2 dell'HUB. Dopo averlo sbloccato, apri il Costruttore e seleziona **Nuova strada** nella colonna a sinistra. Il gruppo **Pezzi stradali** contiene tutti gli undici pezzi. Per raccordare un modulo prefabbricato, punta a un'estremità e usa la rotella per scegliere l'attacco del nuovo pezzo.

Con **Strada flessibile**, fai clic su un'estremità esistente, punta al terreno, a una fondazione o a un raccordo alla quota desiderata e conferma con un secondo clic. La rotella regola l'orientamento dell'uscita quando è libera. Il tratto entra ed esce in orizzontale, con pendenza massima del 20%. Ogni posa richiede almeno 8 m in orizzontale, consente fino a 500 m tra le estremità e impone un raggio minimo di 24 m al centro della carreggiata. Puoi concatenare i tratti partendo dall'estremità appena posata. Infinite Zoop può restare installato, ma la posa flessibile usa la propria anteprima e il proprio aggancio.

## Varianti aggiunte nella 0.3.0

Nel Costruttore, sotto **Nuova strada → Varianti flessibili**, trovi tre asfalti da confrontare (fine, granulare e chiaro), oltre alle versioni **lampioni**, **piloni** e **segnaletica**. Tutte partono da una superficie o da un raccordo e offrono uno spessore di 1, 2 o 4 m nella modalità di costruzione. Hanno marciapiedi alti 18 cm. La versione segnaletica aggiunge frecce e pittogrammi per camion e pedoni.

I lampioni sono distribuiti a coppie sui due bordi con intervalli fino a circa 32 m. I piloni, con colonne da 12 m, sono disposti a intervalli fino a circa 40 m lungo il tratto. L'altezza delle colonne è fissa. Il Costruttore mostra entrambi durante l'anteprima.

Il gruppo **Marciapiedi rialzati** contiene dieci moduli nuovi ricavati dalle forme prefabbricate originali. Nel gruppo **Pezzi stradali** rimangono gli undici pezzi delle versioni precedenti.

Nella **0.3.1** i lampioni sono più grandi, hanno pali alti 9,5 m e seguono il ciclo giorno-notte del gioco. La ricetta della versione con segnaletica è stata ritirata dal menu. I tratti con segnaletica già posati possono ancora essere caricati.

## Compilazione

1. Prepara lo [Starter Project SML v3.12.1](https://github.com/satisfactorymodding/SatisfactoryModLoader/tree/v3.12.1) con [Unreal Engine CSS 5.6.1 e Wwise](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/dependencies.html). Per la build di riferimento, la revisione minima dell'editor indicata è `5.6.1-css-87`.
2. Estrai la cartella `Strada32` in `Mods` nello Starter Project. Al termine deve esistere `Mods/Strada32/Strada32.uplugin`. Compila il target `FactoryEditor` in configurazione `Win64 Development`.
3. Esegui `Tools/import_into_unreal.py` con Python nell'editor CSS aperto sullo Starter Project. Il comando è disponibile in **File → Execute Python Script**. Lo script genera materiali, mesh, Blueprint, ricette e traguardo. Controlla misure e collisioni dopo l'importazione.
4. Genera il pacchetto Windows con [Alpakit](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html), poi prova i pezzi in un salvataggio di test.

Se modifichi larghezza o geometria, rigenera i FBX e i metadati insieme eseguendo `Tools/export_roads.py` in Blender 5.2. Lo script Unreal riusa le risorse che trova già importate. Per applicare nuove geometrie, reimporta le relative mesh nel progetto prima di rieseguire lo script.

## Verifiche

I dieci FBX sono stati reimportati in Blender e verificati per scala, materiali, sagome di collisione e larghezza ai raccordi. È stata verificata geometricamente la coincidenza delle superfici per tutte le 529 coppie ordinate di estremità.

In gioco restano da verificare la disponibilità nel menu, l'aggancio tramite la pistola da costruzione, il passaggio dei camion sulle giunzioni e il salvataggio e ricaricamento dei pezzi.

