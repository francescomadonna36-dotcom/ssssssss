HEXA STUDIOS MENU - codice sorgente
Creato da 17nexii
===================================

Compila su Windows x64 con gli strumenti C++ di Visual Studio:
  build_port.bat

Il risultato e' RobRunPort.exe. Il menu HTML viene incorporato come risorsa
e WebView2LoaderStatic.lib viene collegata nell'eseguibile. Per questo la
cartella "finale" del pacchetto contiene soltanto HexaStudiosMenu.exe.

La cartella WebView2SDK contiene gli header e la libreria statica necessari
alla compilazione; le relative condizioni sono in WebView2SDK/LICENSE.txt.
Microsoft Edge WebView2 Runtime deve comunque essere installato nel sistema
per visualizzare il menu.

Tasti: Insert apre/chiude il menu, F1 mostra/nasconde l'overlay, End esce.
Il menu e i messaggi dinamici sono in inglese.
Se si apre l'EXE dall'anteprima di uno ZIP, il programma chiede di estrarlo
prima sul Desktop o in un'altra cartella. L'avvio normale mostra prima la
schermata della license key. La key viene verificata via HTTPS su
https://www.nxtweak.com/hexa-api/index.php, poi salvata in
%LOCALAPPDATA%\hexacfg\license.key e verificata online a ogni avvio.
La vecchia key locale Admin252 non sblocca questa versione.
Le licenze normali si legano alla prima installazione: un token casuale e'
protetto da Windows DPAPI in %LOCALAPPDATA%\hexacfg\license-device.bin.
Il token resta uguale dopo lo spoof e dopo Fix Cheat. La key admin e' esente.
Admin puo' usare Reset device su una key: la prossima attivazione lega un
nuovo dispositivo senza azzerare il tempo gia' trascorso. La scheda con la
nuova key si chiude dopo 10 secondi; la key resta nell'elenco Admin.
Il codice dell'API PHP e' in licensing-server. Il file config.php effettivo
e la key admin sono separati dal codice sorgente e gia' caricati su Aruba.
L'account admin vede la sezione Admin in fondo alla barra laterale e puo'
creare licenze da 1 giorno, 3 giorni, 1 settimana, 30 giorni o lifetime.
Le nuove key usano il formato HEXA-XXXXX-XXXXX-XXXXX-XXXXX. Le vecchie HX-
restano valide. La durata decorre dalla prima attivazione. La key viene mostrata
per intero nell'elenco Admin e si puo' cercare. Le key revocate non sono
mostrate. Il server salva l'hash per la verifica e una copia cifrata per
la visualizzazione Admin. Le key create con la vecchia API erano salvate
solo come hash: si possono trovare inserendo la key completa, ma non
ricostruire dall'hash. Per le licenze normali, in alto a destra il launcher
mostra il tempo residuo aggiornato ogni secondo; per lifetime mostra Lifetime.
Solo dopo lo sblocco sono accessibili Start e Settings. Start ROB RUN avvia il gioco
tramite Steam (appid 4262460), attende il processo e poi apre l'overlay.
Il launcher segue la prima schermata CATKID fornita dall'utente: barra superiore
sottile, link laterali, contenuto essenziale e rete animata sullo sfondo.
Usa il blu e l'antracite del menu. Il logo blu originale resta nel launcher.
Se il gioco e' gia' aperto, passa direttamente all'overlay.
Settings cambia solo il colore principale del launcher. Il menu mantiene il
suo colore blu. Il cerchio FOV dell'aim assist e' sempre bianco. Le impostazioni
del menu si salvano automaticamente in %LOCALAPPDATA%\hexacfg\CoreRR.cfg.
Anche Instant Inventory Reveal viene salvato in CoreRR.cfg e ripristinato
all'avvio successivo; i profili precedenti senza questa voce mantengono Off.
Le pagine Aim e Loot raggruppano i controlli in due colonne ordinate. Il triggerbot,
presente nel vecchio menu CHEEKOS, spara una volta quando il mirino entra nel
raggio di un bersaglio valido e si riattiva quando il mirino ne esce. Funziona
anche con l'aim assist spento; usa i filtri del bersaglio della pagina Aim.
No Recoil e No Spread sono nel riquadro Weapon handling.
Aim assist, Silent aim e Triggerbot escludono sempre membri del proprio party,
membri del clan e colleghi poliziotti. L'opzione ESP Ignore friends, attiva
per impostazione iniziale, nasconde membri del party e amici marcati a mano
da ESP e radar. Se disattivata li mostra, senza cambiare l'esclusione dall'aim.
Il filtro Ignore civilians resta separato: esclude il ruolo Citizen/Civilian
da Aim assist, Triggerbot e Silent aim solo quando e' attivato.
Le vecchie impostazioni aa_target_clan e
aa_target_police vengono ignorate quando si carica un CoreRR.cfg precedente.
Un precedente CoreRR.cfg accanto all'EXE viene importato al primo avvio.
La scritta mobile con opacita' 60% compare con licenze non admin e non
compare con la key admin. --demo --watermark-preview
permette una prova offline della scritta, senza leggere il gioco.
Il launcher conserva il logo blu originale in hexa-logo.png. Solo il menu usa
il wordmark bianco originale fornito dall'utente, in hexa-wordmark.png. Entrambe
le immagini sono incorporate nell'EXE. Il menu segue la schermata scura/blu
fornita dall'utente: barra laterale piena, riquadri piatti e controlli blu.
La sezione
Players separa visibilita', rendering, sessione, veicoli e distanze.
Gli scheletri in piedi mantengono per un breve intervallo l'ultima posa
validata quando una singola lettura del rig non riesce.
Scheletro e chams non vengono disegnati per giocatori a terra, morti o con
salute confermata a zero. Il FOV di Silent aim ha un interruttore separato e
viene disegnato in rosso; il FOV di Aim assist resta bianco.
In Players > Rendering, Ignore visible appare sotto Chams quando Chams e'
attivo. Usa la geometria di visibilita' gia' usata dall'aim: se testa o torso
sono confermati visibili, non disegna i chams di quel giocatore. Quando i dati
della geometria non sono disponibili, mantiene i chams visibili.
L'overlay riallinea il rettangolo alla finestra del gioco a ogni ridisegno.
La camera letta subito prima del disegno viene usata solo con pose campionate
entro 16 ms, evitando di proiettare rig vecchi su una camera piu' recente.
Il lettore attende 1 ms dopo ogni snapshot prima di riprovare. Con giocatori
visibili, il renderer richiede al massimo un frame ogni 1 ms; le presentazioni
effettive dipendono da letture, GPU e monitor. La camera viene aggiornata
subito prima del disegno.
Le letture di posizione dell'ultimo istante danno priorita' ai 16 giocatori
piu' vicini entro 150 m, indipendentemente dall'ordine della lista di gioco.
La pagina Colors salva i colori per Cop, Citizen (anche Civilian), Criminal
(anche Robber), Clan e Police coworkers nello stesso file CoreRR.cfg.

Il backend di lettura della memoria richiede un driver gia' disponibile nella
sessione Windows. Il sorgente e il mapper di quel driver non sono inclusi:
non fanno parte del codice di questo eseguibile. Compilare il progetto o
superare --selftest non garantisce che il backend sia operativo nel gioco.

Questa versione non contiene la sezione Personaggio o il modello Arisa Anime.
Non contiene file di configurazione, cache, log personali o binari di test.
