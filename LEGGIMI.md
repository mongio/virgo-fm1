# Mario Texture's VIRGO 0.7.4 – onde gravitazionali per l'M-VAVE FM-1

Firmware synth per l'FM-1: ogni nota è una coalescenza di buchi neri (inspiral → fusione → ringdown), 4 eventi insieme.
Fratello di [GRANA](https://github.com/mongio/grana-fm1), costruito sullo stesso impianto (Dinghy / Felucca), GPL-3.0.

*[English: README.md](README.md)*

> Firmware non ufficiale: non è fatto né approvato da M-VAVE, non è affiliato con la collaborazione Virgo. Si installa e
> si disinstalla via USB; per tornare al firmware originale reinstallalo con l'updater ufficiale o con
> l'[FM-1 Firmware Hub](https://fm1.designburgapps.com). Uso a tuo rischio.

## Installare
1. Dalla pagina [Releases](../../releases) scarica `virgo-editor-X.Y.html` e aprilo in **Chrome o Edge** (servono Web MIDI e WebUSB).
2. Prova VIRGO nel simulatore della pagina: è lo stesso codice che gira sull'FM-1. Nella pagina c'è anche la guida completa, con le foto di tutte le pagine.
3. Collega l'FM-1 via USB e premi **Installa VIRGO**; resta sulla scheda fino alla fine. Con la casella Bluetooth installi VIRGO + Bluetooth (SMC-Mixer).
4. I preset, i campioni e le impostazioni di GRANA restano in memoria e tornano quando reinstalli GRANA.

Soccorso: accendi l'FM-1 tenendo premuto **OCT−** (parte solo l'aggiornamento via USB) e reinstalla. Nel caso peggiore usa
il kit di pronto soccorso in [rescue/ di GRANA](https://github.com/mongio/grana-fm1/tree/main/rescue): rimette GRANA, poi
reinstalli VIRGO dal suo editor.

## File
- firmware/src/virgo.c          parametri, eventi, preset (48, a 0x93000), impostazioni (0x96000), catalogo, RUN
- firmware/src/virgo_dsp.c      il suono: chirp con i modi (2,2) (3,3) (4,4) (2,1), due polarizzazioni, ringdown a
                                risonatori complessi (modi quasi-normali di Kerr), rumore del rivelatore, cielo,
                                interferometro (bracci + Fabry-Perot), riverbero Dattorro a 22 kHz
- firmware/src/virgo_ui.c       lo schermo 240x240 antialiasato (vgfx.c, caratteri Inter da tools/gen_aafont.py)
- firmware/src/virgo_panel.c    pulsanti, MIDI, LEARN, clock, SysEx (banca utente come GRANA 1.6, preset 21..26)
- firmware/src/virgo_bt.c, virgo_smc.c   Bluetooth e SMC-Mixer (da GRANA)
- tools/gen_virgo_tables.py     tabelle (seno, log2/exp2, modi quasi-normali di Berti-Cardoso-Will, catalogo)
- web/virgo.template.html, web/make_virgo_page.py   la pagina: installazione, banca utente, guida

## Compilare
    ./build.sh --release 0.6          # build/virgo-0.6.fwsc (FM-1_976)
    ./build.sh --release 0.6 --bt     # build/virgo-0.6-bluetooth.fwsc (FM-1_986)
    APP_VER=0.6 sh web/build_virgo_wasm.sh
    python3 web/make_virgo_page.py 0.6
Dalla 0.6 si compila anche con il compilatore aperto LLVM per pi32v2 (github.com/jvitkauskas/pi32v2-llvm, release
pi32v2-23.1.5-5) attraverso il suo "drop-in" (tools/dropin/make_dropin.sh di pi32v2-isa) al posto della toolchain JieLi:
JIELI_TOOLCHAIN punta alla cartella del drop-in. Con LLVM la chiamata dall'interrupt audio (in flash) al codice audio in
RAM passa da un puntatore (app_audio_p in platform.c): lld non mette ponti per i salti lunghi.
Prova sul computer: cc -O1 -DDINGHY_HOST -Ifirmware/src -Ifirmware/gen -o build/host/virgo firmware/src/virgo.c,
poi build/host/virgo build/host/out script.txt (schermi PPM e WAV; build/host/ubank.bin come banca utente).

## Memoria
Preset e impostazioni in 0x93000..0x97000 (libera su FM-1): GRANA (preset a 0x97000, impostazioni a 0xFC000) resta intatto.
Banca utente condivisa con GRANA a 0x9B000. Codice 154 KB (206 KB con BT), RAM 28,6 KB (39,3 KB), pool 278 KB.
Carico audio misurato in fm1-emu: 2,1–2,7 ms su 5,8 con 4 eventi e tutti gli effetti.

## Novità 0.7.4 – KNOB: fila o griglia

- SCHERMO, primo knob KNOB (al posto di INGRANDIMENTO): GRANDE (fila, girando un knob nome e valore in grande),
  FILA (si accende solo la colonna girata), GRIGLIA (due file da due con i nomi interi, come nella 0.7.1).
- PRESET (quarto knob): girandolo, COLORE passa da solo su PRESET (prima non succedeva niente se COLORE era su un
  altro valore).

## Novità 0.7.3 – pagina SCHERMO

- GLO ora apre AUDIO, SCHERMO, MIDI (e BLUETOOTH). SCHERMO:
  - INGRANDIMENTO: SI (come la 0.7.2), girando un knob nome e valore compaiono in grande; NO, si accende solo la
    colonna del knob e lo schermo resta visibile (anche girandone due insieme).
  - LUCE TASTI: spostata qui dalla pagina MIDI.
  - COLORE: PAGINE (ogni pagina il suo colore, come prima), PRESET (il colore del preset) o un colore per tutto:
    VERDE, AMBRA, GHIACCIO, ROSSO, VIOLA, BIANCO.
  - PRESET: con COLORE su PRESET, il colore di questo preset (segna il preset modificato, si tiene con SAVE).
- Impostazioni e preset vecchi restano validi (INGRANDIMENTO SI, COLORE PAGINE).

## Novità 0.7.2 – i knob in fila

- Sul display i 4 knob stanno in una sola fila, nello stesso ordine di quelli dell'FM-1: nome corto, arco, valore.
  Girandone uno, per 1,3 s il suo nome intero e il valore compaiono in grande al posto della fila, con un segno che
  dice quale dei quattro è.

## Novità 0.7.1 – antenna più sicura, CERCA, PLAY verde

- Con il Bluetooth spento l'antenna avvia la radio senza mai accendere il Bluetooth né le sue interruzioni (nella 0.7
  per un attimo sì: probabile causa della schermata rossa).
- Se la ricezione WiFi sbaglia 20 volte di fila l'antenna si ferma da sola: "ANTENNA FERMATA: ERRORI WIFI".
- L'antenna cambia canale ogni 400 ms (prima 180).
- ANTENNA: nuovo modo CERCA, l'ago va verso la stazione dell'evento che suona; più forte la rete, più vicino.
- Pagina MIDI: BUCHI AUDIO (quante volte l'audio si è fermato più di 20 ms, e il più lungo), gli errori WiFi e quanto
  dopo un cambio di canale è arrivato l'ultimo buco.
- Schermata di crash: dopo il riavvio resta finché non si preme un tasto (registri, CTX con pagina, antenna,
  Bluetooth), come Mariotronics.
- PLAY verde al posto del rosso (il secondo LED del tasto, come Mariotronics 1.21), anche come luce di fondo.

## Novità 0.7 – l'antenna WiFi, la sintonia fluida

- **ANTENNA** (ENV ×3, solo in VIRGO + Bluetooth): il WiFi dell'FM-1 ascolta le reti attorno senza collegarsi a
  nessuna (nome, canale, potenza dei beacon; codice preso da Mariotronics e dal suo driver WiFi). Tre segnali:
  POTENZA (la rete seguita), ETERE (quanto si muove) e RETI (quante). ANTENNA: OFF, ASCOLTO, SINTONIA (la RADIO si
  sintonizza da sola sulle reti, che diventano stazioni sulla scala), MISTA (l'etere muove l'ago attorno a SINTONIA).
  RETE: AUTO o una per nome. SOGLIA: l'ETERE oltre la soglia fa partire un evento (una rivelazione). LISCIATURA.
- **MOD A e MOD B**: sorgenti POTENZA, ETERE, RETI; destinazione SINTONIA.
- **SINTONIA fluida**: un decimo di passo girando piano, passi interi girando svelto; l'ago scivola (circa 45 ms)
  invece di saltare. Via MIDI (CC 93) tutta la scala in 128 passi.
- Preset: nuovo record (101 parametri); quelli della 0.4 … 0.6.3 vengono convertiti una volta e suonano uguali.
- Nel simulatore dell'editor l'antenna sente cinque reti finte.

## Novità 0.6.3 – il RUN come nella 0.6.1, luce dei tasti
- Gli eventi del RUN restano tenuti finché il RUN suona, come nella 0.6.1: TONNETZ, ORBITE 2:3 e gli altri preset col RUN tornano identici alla 0.6.1. Quando fermi il RUN (PLAY, MIDI STOP o TASSO a 0) le code vanno in rilascio e chi aspettava una FUSIONE A COMANDO si fonde: niente resta acceso.
- REC e catalogo come nella 0.6.2: un evento che finisce da solo.
- CORO VIRGO torna com'era nella 0.6.1 (FUSIONE A COMANDO, INVERSO 60 %); il CORO VIRGO in memoria modificato dalla 0.6.2 viene ripristinato una volta sola all'accensione.
- Pagina MIDI: LUCE TASTI (manopola 4) PIENA / MEZZA / SPENTA, la luce di fondo dei tasti non premuti, salvata nelle impostazioni (come in NeckarGanga). LEARN (manopola 3) ora sceglie anche cosa cancella OCT+: CANC. TUTTE, CANC. ULTIMA, SPENTO, ATTIVO.

## Novità 0.6.2 – code che finiscono
- Gli eventi di RUN, di REC e del catalogo sono come un tasto premuto e lasciato subito: dopo il ringdown la coda va in rilascio (RILASCIO ne decide la durata). Prima restavano "tenuti" per sempre e la coda non finiva mai, anche a RUN fermo (c'era già nella 0.5).
- CORO VIRGO non è più in FUSIONE A COMANDO (i suoi eventi aspettavano REC per sempre); resta INVERSO 60 %. Il CORO VIRGO già in memoria viene corretto una volta sola all'accensione; se poi scegli A COMANDO e salvi, resta.
- Le code restano solo per scelta: HOLD / HOLD INFINITO, CONGELA e FUSIONE AL RILASCIO mentre tieni il tasto, FUSIONE A COMANDO finché non premi REC.

## Novità 0.6.1 – correzioni
- Preset che sparivano allo spegnimento: la flash veniva scritta solo a voci tutte spente, e alcune voci non si spegnevano mai (sotto). Ora un preset salvato va in flash entro 2,5 s anche mentre suona; anche l'ultimo preset usato viene ricordato (entro 3 s a silenzio, 20 s al massimo) e all'accensione si riparte da lì.
- CORDA: la corda teneva per sempre un filo di suono (arrotondamento nel giro della corda) e la voce non finiva: LED dei tasti accesi, voci occupate, CPU sprecata. Corretto.
- Il riduttore di CPU, quando deve togliere una voce, toglie prima quelle in coda o rilascio e mai una appena suonata (prima toglieva la più piana, cioè spesso il tasto appena premuto: si sentiva solo "aprirsi il VCA").
- Cambiando preset, gli eventi ancora in spirale (in NEUTRONI e ORBITE 2:3 durano più di un minuto) si fondono in 1,5 s e la coda finisce da sola; uscendo da FUSIONE A COMANDO, gli eventi in attesa si fondono.
- PAN nelle MOD A/B: ora sposta la voce su tutta la larghezza, a potenza costante (prima al massimo a metà).

## Novità 0.6 – evento, Turing, ritmo, scale dalla fisica, batteria
- Batteria nell'intestazione, in alto a destra: pila a 4 tacche con le soglie del firmware M-VAVE (canale 3 dell'ADC: ≥591 quattro verdi, ≥561 tre verdi, ≥531 due ambra, sotto una rossa che lampeggia), 4 punti di isteresi, fulmine verde con l'USB. A una tacca compare "BATTERIA SCARICA" una volta. Il valore letto è nella pagina MIDI (BATT n), per controllare le soglie. Nell'intestazione eventi e spia BT si spostano di 20 px a sinistra.
- EVENTO (SEL ×4): FUSIONE AUTOMATICA / AL RILASCIO (la binaria resta sull'ultima orbita finché tieni il tasto) / A COMANDO (aspetta REC, anche gli eventi di RUN); TUFFO, il tempo in cui si consuma il resto del chirp quando lasci o comandi (20 ms – 3 s); CONGELA, il ringdown allungato di 2^(n/10) mentre il tasto è tenuto (o HOLD), fermo a 100; INVERSO, la probabilità di un evento al contrario (i modi crescono fino alla fusione, poi il chirp scende e si spegne; con DÉJÀ VU anche il verso torna nel giro).
- TURING (ARP ×3): le note di RUN da un registro a scorrimento come la Turing Machine (LUNGHEZZA 2–16, CAMBIO 0 bloccato … 100 tutto nuovo); NOTE TURING fra ESTENSIONE gradi della scala dal tasto più basso, NOTE SUBARMONICHE fra 1/1 … 1/DIVISORI di un'ottava sopra il tasto più alto, intonate pure.
- RITMO (ARP ×4): EUCLIDEO (COLPI su PASSI, ROTAZIONE) o POLIRITMO (divisori A e B, SFASAMENTO) sulla griglia di TEMPO (LIBERO: sedicesimi); TASSO diventa la probabilità di ogni colpo.
- SCALA: DAL RESTO (i modi del buco nero finale e i loro rapporti, alla ROTAZIONE di adesso) e ORBITALE (1/1 5/4 4/3 7/5 3/2 8/5 5/3 7/4). Fuori dai semitoni: valgono per CHIRP SCALA, ACCORDO e le note di RUN.
- REC con FUSIONE A COMANDO fonde gli eventi in attesa (anche il REC dello SMC-Mixer); senza eventi in attesa fa un evento come prima.
- Preset: 96 parametri (il record era già da 96). Quelli della 0.4 e 0.5 prendono EVENTO automatico, TURING e RITMO spenti; i preset di fabbrica rimasti con il loro nome ricevono i ritocchi della 0.6: BUCHI NERI (al rilascio, congela), CIELO LISA (inverso 35%), CATALOGO O4 (Turing), TONNETZ (euclideo 7 su 16, scala orbitale), ORBITE 2:3 (poliritmo 3:2, subarmoniche), CORDA NERA (scala dal resto, congela), CORO VIRGO (inverso, fusione a comando). CC 104–115 i parametri nuovi.
- Compilata con il compilatore aperto LLVM (vedi Compilare). Nell'emulatore del chip, con un accordo di 4 note FM, il carico è circa il 4 % più alto della 0.5.1 compilata con JieLi.

## Novità 0.2
- Pagine nuove: ARMONIA e FUSIONI (HOME ×2, ×3), MOTORE (SEL ×2), FILTRO (FX, poi INTERFEROMETRO), MOD A e MOD B (LFO, poi CIELO). 15 pagine.
- Armonia dalla coalescenza: INTERVALLO dalle masse (secondo modo sull'intervallo del rapporto), SCALA (13, compresa DA ROTAZIONE), TONICA, CHIRP GLISSANDO / SCALA / ARMONICI.
- Fusioni gerarchiche: OFF / RUN / TASTI / RUN+TASTI. Ogni evento parte dal resto del precedente; l'accordo si muove nel Tonnetz (P, L, R secondo il rapporto delle masse), GRAVITÀ riporta alla tonica; oltre 150 M☉ ricomincia. TONFO (colpo della fusione), SUB.
- Motore FM: i quattro modi come operatori; algoritmi AUTO, BINARIA, SPIRALE, ANELLO, CAMPANA; indice ∝ v², massimo alla fusione; SATURAZIONE.
- Filtro RIVELATORE / BASSO / BANDA / ALTO che insegue il chirp; risonanza dal Q del ringdown; DISTANZA lo chiude.
- Due modulazioni: 9 sorgenti (strain, frequenza, inviluppo, fusione, precessione, orbita, LFO, caso, velocity) su 10 destinazioni.
- RUN: TEMPO ORBITE 2:3 (poliritmo da risonanza orbitale); con GERARCHIA RUN le note seguono l'accordo.
- Preset: formato 2 (64 parametri); quelli della 0.1 si convertono da soli. 10 di fabbrica (nuovi: TONNETZ, ORBITE 2:3).
- Editor: l'editor dei campioni di GRANA (forma d'onda, tagli, zoom, guadagno, dissolvenze, normalizza, HIFI/LOFI, 22/11 kHz, ascolto); apri e salva banche .grnb; la banca resta nel browser.
- SMC-Mixer: fader INDICE e FREQUENZA filtro al posto di MIX interferometro e CIELO; manopole 7–8 SATURAZIONE e RISONANZA; SELECT 1–8 sulle pagine nuove.

## Novità 0.3 – il motore sonoro
- MOTORE ha quattro motori nuovi oltre a ONDA e FM; il terzo knob cambia nome con il motore:
  - NEBULOSA (APERTURA): cinque seghe band-limited (polyBLEP); lo spread si chiude in unisono alla fusione e si riapre nella coda.
  - PIEGA (PIEGHE): wavefolder West Coast (sin(pi/2 G x)); le pieghe crescono come v^2 e si richiudono con il ringdown (come un low pass gate).
  - CORDA (BRILLANZA): corda Karplus-Strong accordata sulla nota del ringdown; il chirp a dente di sega la fa risuonare, la fusione la pizzica, i modi del resto la tengono viva.
  - VOCE (VOCALE): due seghe in tre formanti (u o a e i) con vibrato e un filo di respiro; la vocale si apre verso la fusione e si richiude.
  - Con i motori l'inspiral sale come f^(1/3) (presente da subito); dopo la fusione il motore scivola sulla nota e segue l'inviluppo del modo (2,2,0); i modi restano sotto, più piano.
- Pagina nuova SPAZIO (GLO ×2): CORO (ensemble a due voci incrociate), ECO (ping-pong a 11025 Hz, 1/16 … 1/4., a tempo, anche col clock MIDI), TEMPO ECO, RITORNO.
- Più corpo per tutti: CODA ora è il livello di sostegno (fino al 77 %); filtro passa-banda con Q al massimo ~9 e +3,5 dB; preset di fabbrica con il filtro vicino alla nota.
- Corretti: coseno sfasato della 0.2 (ringdown e FM leggermente stonati), salto di livello del filtro alla fusione, click della voce INTERVALLO alla fusione, click delle note ribattute in CHIRP SCALA, click delle voci rubate (coda di 3 ms), overflow del volume con somme forti.
- Preset di fabbrica nuovi: NEBULOSA, MAREA (PIEGA), CORDA NERA, CORO VIRGO (posti 11–14, se liberi). I preset della 0.2 si caricano con SPAZIO a CORO 30.
- CPU (fm1-emu, 4 voci tenute): FM 3,4 ms, NEBULOSA 3,9 ms, VOCE 3,9 ms su 5,8. Il cielo ora gira a 22 kHz; se un blocco supera 4,4 ms il successivo salta il cielo.

## Novità 0.4
- RIVERBERO denso e lungo: sei diffusori in ingresso, quattro allpass in più nella vasca, vasca modulata (niente metallo nelle code lunghe); CODA RIV. fino a 0,998 (code di minuti). Pagina RIVERBERO (GLO ×2): DENSITÀ, BRILLANZA, MOVIMENTO, PRE-DELAY (0–100 ms). Attenzione: CODA RIV. ora allunga molto di più a parità di valore.
- FINALE (SEL ×2): FINALE (il tempo del chirp piegato: IMPROVVISO … FISICO … DISTESO), PICCO (×0,5 … ×2 la frequenza della fusione), SOSPENSIONE (la cima tenuta fino a 8 s), APPRODO (scivolo dalla fusione alla nota, fino a 1,5 s, anche per ONDA e FM: i risonatori glissano). DURATA fino a 3 minuti (125).
- DÉJÀ VU (ARP ×2), alla Marbles: DÉJÀ VU (0 caso, 50 bloccato, oltre 50 salti nel giro), LUNGHEZZA 1–16, DISPERSIONE, SU (RUN / RUN+TASTI). Vale per note, masse, distanza, rotazione e ritmo di RUN. ARP ora alterna RUN e DÉJÀ VU; RUN si accende con PLAY.
- RADIO (ENV ×2): ogni evento ha una stazione (massa di chirp 1–100 M☉). SINTONIA lontana: statica (fruscio AM, crepitii, evanescenza); vicino: fischio di battimento e onda stonata; sulla stazione: onda trovata. RADIO, SINTONIA, SELETTIVITÀ, STATICA.
- Preset formato 3 (80 parametri in 96); quelli di 0.1, 0.2 e 0.3 si convertono da soli. Carattere É aggiunto.
- CPU (fm1-emu, 4 voci tenute): FM 3,8 ms, NEBULOSA 4,2 ms su 5,8. Sopra 4,4 ms il blocco dopo salta il cielo; sopra 4,9 anche rumore e coro.

## Novità 0.4.1 – processore e volume
- Il codice audio e le sue tabelle (seno, log2, exp2) girano dalla RAM interna (sezione .fast_text in RAMTEXT, che ora usa anche 0x01C06000–0x01C08000), non più dalla flash attraverso la cache. Le funzioni piccole sono always_inline: tra RAM e flash non ci sono chiamate dirette (troppo lontane per un call).
- Governatore: se un blocco audio supera il 75 % del suo tempo (90 %: subito), i blocchi dopo lasciano il CIELO e il CORO; poi il RUMORE e i modi sotto i motori; poi una voce, poi due (sfumano in 12 ms). Torna indietro un passo ogni mezzo secondo sotto il 55 %. Sotto le quattro lucine dell'header: linea ambra = il processore sta riducendo.
- Limitatore in uscita a −3 dB (attacco istantaneo, rilascio 120 ms) e 3 dB in meno di volume generale; la CORDA 4 dB più bassa. Linea rossa nell'header = il limitatore sta lavorando. Pagina MIDI: AUDIO, RIDUZIONE, LIMITATORE.
- Corretto: con NEBULOSA, PIEGA e VOCE i modi sotto il motore facevano un'inutile modulazione FM (CAMPANA) con valori non inizializzati: più CPU e un po' di sporco.
- I modi spenti non si calcolano più; il microsismo calcola il suo seno una volta per blocco.
- CAMPIONE: mentre giri SUONO o INIZIO il campione si ricarica solo quando la manopola si ferma (200 ms): prima si decodificava tutto a ogni scatto.

## Novità 0.5 – effetti riordinati, shimmer, audio
- FX ora contiene tutti gli effetti: FILTRO → INTERFEROMETRO → RIVERBERO (RIVERBERO, CODA RIV., DENSITÀ, BRILLANZA) → SHIMMER → SPAZIO.
- SHIMMER (FX ×4): due testine dentro la vasca leggono il suono trasposto e lo rimettono nel giro. TIPO: OTTAVA, QUINTA, KERR (l'intervallo fra i primi due modi del buco nero, cambia con la ROTAZIONE), REDSHIFT (scende di ottava), SPIRALE (semitoni in una scala che gira). Nella stessa pagina MOVIMENTO e PRE-DELAY del riverbero. Il guadagno dello shimmer e la coda del riverbero sono legati (dec² + g² ≤ 0,995): la coda non esplode neanche al massimo.
- GLO ora è AUDIO → MIDI (→ BLUETOOTH). AUDIO: VOLUME, BPM, COMP/LIMIT (compressore morbido: la manopola abbassa la soglia e alza il rapporto, con guadagno di compensazione; OFF = solo limitatore), STEREO (MONO, STRETTO, NORMALE, LARGO fino al 160 %; oltre, AUTOPAN da 0,05 a ~8 Hz, a potenza costante). La pagina mostra livelli, riduzione del compressore, campo stereo con il punto dell'autopan, BPM.
- Il BPM è il tempo di RUN (se il clock MIDI non arriva) e dell'ECO di SPAZIO.
- HOLD: HOME tenuto 0,6 s gira HOLD (le code restano) → HOLD INFINITO (le code si fermano e non calano più) → spento. Il pedale di sustain (CC 64) fa HOLD.
- SMC-Mixer: MUTE 1 HOLD, MUTE 2 HOLD INFINITO, MUTE 3–8 aprono FINALE, RADIO, DÉJÀ VU, RIVERBERO, SHIMMER, SPAZIO.
- Schermata iniziale: "Mario Texture's" sopra VIRGO.
- Riverbero: la vasca lavora 12 dB più in basso (ingresso ÷4, uscita ×4). Prima con code lunghe e accordi forti la vasca poteva saturare internamente: è la causa probabile dei rari click di saturazione della 0.4.1. Limitatore finale a −1 dB (era −3; il volume generale resta 3 dB sotto la 0.4).
- Preset: 84 parametri; quelli di 0.4 prendono shimmer spento, COMP/LIMIT al 20 % (leggero), stereo NORMALE. Alcuni preset di fabbrica (CIELO LISA, CORO VIRGO, NEBULOSA, CORDA NERA, TONNETZ) hanno lo shimmer acceso.
