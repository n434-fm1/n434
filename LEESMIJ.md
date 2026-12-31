# N434 v1.10.1

Synthesizer-firmware voor de M-VAVE FM-1, gebouwd op Dinghy.

This manual in English: [MANUAL.md](MANUAL.md).

## Nieuw in v1.10.1

- Nieuwe beelden bij het opstarten.
- Het tabblad Cockpit (beta) van `n434.html` staat nu achteraan. Verder is alles hetzelfde als in v1.10.0.

## Nieuw in v1.10.0

- **Cockpit (beta)** op `n434.html`: live spelen met een groot scherm. Je ziet wat er speelt en wat er komt, met faders, meters, pads, filter en GROOVE.
- Je klikt of tikt op het scherm en draait tegelijk aan de knoppen van de FM-1. Op een touchscreen kan dat met meer vingers tegelijk.
- Het scherm van de FM-1 kun je eronder openklappen.

Klanken, SETUPs en bediening van de FM-1 zijn hetzelfde als in v1.9.0. Je kunt zonder verlies terug naar v1.9.0; gebruik dan ook de pagina van v1.9.0.
Een back-up van v1.10.0 zet je alleen terug in v1.10.0 of later.

## Nieuw in v1.9.0

- **Drum grid** op `n434.html`: alle ritmes stap voor stap, met muis of toetsenbord. Met kans en slagen per stap, en bewaren op een eigen U-nummer.
- **Song** op `n434.html`: de regels van je nummer in een tabel. Je sleept ze in de volgorde die je wilt.
- Alles wat je verandert, hoor je meteen op de FM-1, ook terwijl de muziek loopt.
- Het probleemrapport (dubbelklik op het versienummer van de pagina) laat ook zien hoe snel de FM-1 antwoordt.

Op de FM-1 zelf is er niets veranderd: klanken, SETUPs en bediening zijn hetzelfde als in v1.8.0. Je kunt zonder verlies terug naar v1.8.0; gebruik dan ook
de pagina van v1.8.0. Een back-up van v1.9.0 zet je alleen terug in v1.9.0 of later.

## Nieuw in v1.8.0

- **Eén pagina voor alles: `n434.html`.** Klanken maken, pianoroll, set list, back-up, MIDI-bestanden en cheat sheet, met één keer Connect. Open hem in
  Chrome of Edge. Wat je verandert, hoor je meteen op de FM-1.
- **GROOVE** (GLO, dan twee klikken SELECT): je noten net naast de maat, voor hiphop en glitchhop. Zie GROOVE verderop.
- **CHANCE per noot** in ROLL: elke noot kan een eigen kans krijgen. Zie CHANCE verderop.
- **TIE** in ROLL: een noot klinkt door in het volgende patroon in plaats van opnieuw te beginnen. Zie TIE verderop.
- **LIVE FX** (in LIVE: SELECT): een filter over de hele mix, en THROW stuurt een spoor één maat lang vol de galm of delay in.
- **Vier demosongs** in de firmware, om te horen wat er kan en om uit elkaar te halen. Zie Demosongs verderop.
- **MIX** (SEL vasthouden) laat naast elke schuif zien hoe hard het spoor klinkt, ook in LIVE. De titelbalk toont welke toetsen wat doen.
- Het scherm achter SAVE vasthouden heet nu SETUP, met WRITE en LOAD naast elkaar. LOAD met werk dat niet bewaard is, heeft een eigen scherm.
- Hersteld: een andere klank op één stap van GRID was vaak bijna stil als het een klank met SOLO was. De noot begint nu meteen met de goede klank.
- Hersteld: de MIDI-pagina bleef hangen bij een drumslag vlak voor het einde.

SETUPs, klanken en back-ups van eerdere versies blijven werken en klinken hetzelfde. Vanaf v1.8.0 blijft alles wat je maakt ook in elke latere versie werken: zie Oud en nieuw door elkaar.
Laad je een SETUP van v1.8.0 in v1.7.1, dan speelt die zonder GROOVE en TIE en klinken noten met een kans altijd. Bewaar je hem daar, dan zijn die drie weg.

## Nieuw in v1.7.1

- Een opruimversie. Op de FM-1 zelf zijn er geen nieuwe functies. Klanken, SETUPs en bediening zijn hetzelfde als in v1.7.0.
- Het geluid kost minder rekenkracht: op de computer gemeten gemiddeld een kwart minder, met exact dezelfde klank.
- Valt de stroom weg tijdens het bewaren van een klank, een drumstel, een eigen arpeggio of de instellingen, dan komt alles bij de
  volgende start terug. Dat gold al voor SETUPs en eigen beats. Het geluid valt bij dat bewaren iets langer weg, ongeveer 0,1 tot 0,3 seconde.
- De instellingen worden nu om de beurt op acht plekken bewaard. Zo slijt het geheugen veel minder snel, ook als je hem jarenlang elke dag gebruikt.
- Komt een klaarstaande SETUP binnen op precies het moment dat je op SAVE drukt of hem nog eens laadt, dan wordt er niets overschreven en
  begint hij niet dubbel.
- Lukt het bewaren van een drumstel niet, dan zie je nu WRITE ERROR.
- Nieuw op de back-uppagina: **Erase**. Je kiest zelf wat je wist, of alles: dan is N434 weer als nieuw. De pagina bewaart eerst een back-up en vraagt dan of je het zeker weet.

Je kunt terug naar v1.7.0. Daar zie je dan de instellingen, K1, K2 en de SET LIST van voordat je v1.7.1 installeerde; al het andere blijft.

## Nieuw in v1.7.0

- **PLAY** start en stopt de muziek. Vasthouden (een halve seconde) is HOLD. **REC** neemt op, en als je de opname stopt, loopt de muziek door.
- **LIVE**: speel je SETUPs achter elkaar zonder gat. GLO vasthouden zet LIVE aan en uit. Zie LIVE verderop.
- **SET LIST**: de derde pagina van SONG, met de volgorde van je nummers.
- **MIDI-bestanden**: de pagina `n434-midi.html` maakt van een SETUP een MIDI-bestand voor je muziekprogramma.
- Laad je een SETUP terwijl de muziek loopt, dan valt hij op de maat in.
- Een SETUP bewaart nu ook wat je per stap instelt: opgenomen knopbewegingen, sound-locks, kans en ratchets.
- MONITOR staat nu achter SETTINGS onder GLO.

Maak voor het bijwerken een back-up. SETUPs van eerdere versies blijven gewoon werken. Ga je terug naar een oudere versie, dan beginnen
daar de instellingen en de drumstellen K1 en K2 opnieuw.

## Nieuw in v1.6.0

- BASS, CHORDS en LEAD hebben elk zestien patronen op ROLL: A tot en met P. KNOB 4 loopt ze langs. Draai je snel, dan
  spring je per heel patroon.
- COPY PATTERN en SONG werken met alle zestien. Een letter tussen haakjes is een patroon zonder noten.
- Een SETUP bewaart alle patronen. Er passen ongeveer 1900 noten in, over de drie sporen samen.

Maak voor het bijwerken een back-up. SETUPs van eerdere versies blijven gewoon werken. Een SETUP die je met v1.6.0 bewaart, staat
op een oudere versie als EMPTY.

## Nieuw in v1.5.1

- Een opruimversie zonder nieuwe functies. Klanken, SETUPs en bediening zijn hetzelfde als in v1.5.0.
- FX NOW ON blijft vier seconden staan na je laatste draai, en verdwijnt meteen als je het effect weer uitzet.
- De back-uppagina is nu in het Engels. Er is ook een Engelse handleiding.

## Nieuw in v1.5.0

- Er zijn 20 SETUPs in plaats van 12. Je bestaande SETUPs verhuizen vanzelf, met hetzelfde nummer. Dat gebeurt één keer, bij de
  eerste start: je ziet dan kort UPDATE onder het beeld.
- Eigen beats hebben eigen nummers: U01 tot en met U88, na d88. Bewerk je een ingebouwde beat, dan stelt SAVE het eerste lege
  U-nummer voor. De ingebouwde beat blijft zoals hij was.
- Een eigen beat die al op een van de nummers d01-d88 stond, blijft daar staan. Naar een U-nummer verplaatsen kan met MOVE.
- Valt de stroom weg tijdens het bewaren van een SETUP, dan heb je daarna de oude of de nieuwe. Er raakt niets kwijt. Dat geldt ook voor je eigen beats.

Maak voor het bijwerken een back-up. Een oudere versie ziet de SETUPs niet die je met v1.5.0 bewaart. Back-ups van oudere versies
kun je gewoon terugzetten; gebruik daarvoor de back-uppagina van v1.5.0 of nieuwer.

## Nieuw in v1.4.0

Kortere routes:
- SEQ gaat meteen naar tekenen: ROLL, en op DRUMS naar GRID. Nog eens SEQ: RECORD, SONG, RHYTHM en (niet op DRUMS) GRID.
  De arpeggiopagina open je door ARP vast te houden.
- GLO gaat meteen naar PERFORM. Nog eens: SOLO + GLIDE, PAN + BEND en SETTINGS.
- SEL vasthouden en een van de eerste vier toetsen van de bovenste rij: meteen naar BASS, CHORDS, LEAD of DRUMS.
- SEL langs DRUMS brengt je daarna terug op je pagina.
- Tempo tikken kan op elke pagina: SEL vasthouden en de laatste toets van de onderste rij tikken.
- FX op een spoor zonder effect: KNOB 1 naar rechts haalt het effect naar dit spoor.
- SAVE een halve seconde vasthouden opent de SETUPs op elke pagina: bewaren, laden of leeg beginnen.

Geen werk meer kwijt:
- Draai je PRESETS weg van een bewerkte klank en weer terug, dan is je bewerking er nog.
- Een bewerkte beat of arpeggio blijft wachten als je een ander nummer kiest, en gaat mee in de SETUP.
- Is er werk dat nergens bewaard is, dan vraagt laden eerst `LOAD 3?`.
- De eerste draai aan een knop op END in SONG maakt alleen de regel. Het patroon verspringt niet meer meteen.

Geluid:
- Draaien aan TIME van een delay tikt niet meer.
- Het volume op MIX werkt nu ook goed bij klanken met een compressor of vervorming, zoals 034.

SETUPs van eerdere versies blijven werken. Een SETUP die je met v1.4.0 bewaart, kan een oudere versie niet helemaal lezen.

## Nieuw in v1.3.1

- Geen klik meer als je van effect wisselt, of een effect aan- of uitzet, terwijl er een toon klinkt (INS-FX en REV/DELAY).
- INS-FX REVERB en GATED REVERB beginnen niet meer met een stoot van het vorige effect.
- STEP FLANGER en STEP FLG SYNC tikken niet meer bij elke stap.
- Met een MIDI-klok van buiten blijft het tempo stabiel. Het schommelde een halve procent. Ook als een browser
  op Windows de klok ongelijkmatig stuurt; MONITOR toont hoeveel dat scheelt (CLK, in ms).
- Een zeldzaam kraakje bij heel zware klanken (CPU rond 100%) is weg.
- MOTION op CLR vraagt nu eerst: `CLEAR MOTION? SAVE = YES`. Met SAVE zijn je opgenomen knopbewegingen gewist; terugdraaien,
  een andere knop of vijf seconden wachten is nee.
- RECORD op DRUMS toont bij PART alleen nog RHY.

## Nieuw in v1.3.0

- SONG: bouw een nummer van regels. Per regel kies je voor elk spoor een patroon, dat doorloopt of één keer speelt (1x).
- BASS, CHORDS en LEAD hebben elk vier patronen op ROLL: A, B, C en D. KNOB 4 loopt ze langs.
- SONG staat onder SEQ. De snelle weg: SEQ een halve seconde vasthouden. De oude SONG en SONG EDIT onder PERFORM zijn weg.
- Een SETUP bewaart alle patronen en zijn eigen song. SETUPs van eerdere versies blijven werken: hun patroon wordt A.
- COPY PATTERN op ROLL kopieert een heel patroon, bijvoorbeeld A naar B.
- Een patroon wissen vraagt nu eerst om bevestiging: CLEAR, dan SAVE.
- De lichtgrijze tekst op het paneel is nu roestbruin en beter leesbaar.
- De volumeknop regelt nu vloeiend. Eerst ging het volume in kleine stapjes, en dat gaf een zachte brom in de klank zolang
  je draaide.
- Een dubbele kick geeft geen tik meer. Eerst werd de vorige slag hard afgekapt als hij nog naklonk.
- Had je een oude SONG? Die staat na het bijwerken op SONG, als regels met alleen drums.
- Na het bewaren van een SETUP kun je meteen uitzetten: na aanzetten komt hij terug.

Je instellingen, USER-klanken en SETUPs van eerdere versies blijven staan. De ingebouwde klanken hebben vanaf v1.2.1 andere
nummers; N434 zet bewaarde nummers zelf om. Maak voor het bijwerken een back-up: een oudere versie kan de song en de
patronen B, C en D niet lezen.

## Wat erin zit

- 160 ingebouwde klanken (001-160), per soort gegroepeerd, en 128 USER-plekken (U001-U128) voor je eigen klanken
- 64 arpeggiostijlen en 64 akkoorden
- 88 ritmes en 88 plekken voor eigen beats, met vier drumstellen: 808, MIX, 909 en HARD
- grid, opname, een song met regels per spoor, LIVE met een eigen speellijst, live-pads en 35 insert-effecten, plus galm en delay

## Uitleg

### Het scherm
Bovenin staan het spoor, het nummer en de naam van de klank. De vier blokjes rechtsboven zijn BASS, CHORDS, LEAD en
DRUMS: rood is het gekozen spoor, een wit puntje betekent dat het spoor vanzelf doorloopt, een plat blokje dat het op MUTE staat. Daaronder staat de pagina,
met vier waarden die je met KNOB 1 t/m 4 draait. Onderin zie je onder meer of ARP, HOLD, CHORD, RHY (ritme) en FX aan staan.

### Draaiknoppen
| Knop | Wat |
|---|---|
| PRESETS | klank kiezen, of het ritme op het spoor DRUMS; heel snel draaien springt met 8 tegelijk |
| ALGORITHM | tempo, op elke pagina |
| SELECT | volgende of vorige pagina binnen dezelfde sectie |
| KNOB 1-4 | de vier waarden op het scherm |

### Knoppen
Druk nog eens op dezelfde knop voor de volgende sectie.

| Knop | Wat |
|---|---|
| HOME | altijd terug naar HOME (SELECT: SEND, TRACKS, MIX). Vasthouden bij een bewerkte klank laat de bewaarde klank horen; druk dan ook op SAVE om je bewerkingen weg te gooien |
| EDIT | oscillator 1, oscillator 2, mix |
| ENV | filter, volume |
| LFO | LFO 1, LFO 2 |
| FX | insert-effect, galm en delay |
| SEQ | ROLL (pianoroll), RECORD, SONG, RHYTHM, GRID; op DRUMS: GRID, RECORD, SONG, RHYTHM. 0,5 s vasthouden: meteen naar SONG |
| GLO | PERFORM (SELECT: PADS, GROOVE); nog eens: SOLO + GLIDE, PAN + BEND en SETTINGS (stemmen, licht, klok). SELECT loopt daar door naar MONITOR, de meetpagina. 0,5 s vasthouden: LIVE aan of uit |
| ARP | arpeggiator aan of uit; vasthouden opent de arpeggiopagina |
| PLAY | ritme en patronen starten en stoppen; op SONG de song. 0,5 s vasthouden: HOLD, de arpeggiator loopt door als je de toetsen loslaat |
| REC | naar de pagina RECORD; daar de opname starten en stoppen. In LIVE: LOOP |
| SAVE | bewaren wat op de pagina staat. 0,5 s vasthouden: alles in een SETUP bewaren, of een SETUP laden |
| SEL | volgende spoor; vasthouden: MIX, MUTE, een spoor kiezen en TAP TEMPO (zie Sporen) |
| OCT- / OCT+ | octaaf lager of hoger; op ROLL schuift het beeld een octaaf |

### Sporen
SEL kiest het volgende spoor: LEAD, DRUMS, BASS, CHORDS. Toetsen, MIDI en alle klankpagina's horen bij het gekozen spoor.
Sneller: houd SEL vast en druk op toets 1, 2, 3 of 4 van de bovenste rij voor BASS, CHORDS, LEAD of DRUMS. Daar staat OP1, OP2, OP3 en OP4 op.
Op de andere toetsen van de bovenste rij staat OP5, OP6, PIT, GLO, MONO en POLY, en de laatste heeft geen naam. N434 gebruikt die namen niet. Staat
hier GLO, dan is dat altijd de knop GLO, nooit de toets.
Elk synthspoor heeft een eigen klank, arpeggiator, akkoordstand, HOLD en octaaf. Wat klinkt, loopt door als je wisselt.

1. Kies BASS, zet ARP aan, houd PLAY een halve seconde vast (HOLD) en speel een toets. De baslijn loopt door.
2. Kies CHORDS en doe hetzelfde met een akkoord.
3. Kies LEAD en speel eroverheen. PLAY start het ritme.

- **DRUMS:** PRESETS kiest het ritme en de toetsen spelen het drumstel. HOME toont SET, STYLE, GRID en LEVEL. EDIT opent
  de tonen van het drumstel. ARP, HOLD, ENV, LFO en FX doen hier niets.
- **MIX (SEL vasthouden vanaf elke pagina, of HOME en dan SELECT):** KNOB 1-4 zijn de volumes. Laat je SEL los, dan ben je
  terug waar je was. De blokjes naast elke schuif laten zien hoe hard dat spoor nu klinkt, dus je ziet welk spoor je wilt dempen: groen,
  geel als het hard wordt, rood als dat spoor alleen al de begrenzer de rest laat wegdrukken. Galm en delay tellen niet mee. Op de MIX-pagina onder HOME spelen de toetsen gewoon; voor MUTE houd je ook daar SEL vast.
  100 is de klank zoals hij is, 127 is iets harder.
  DRUMS staat op een nieuw apparaat op 75: dat mengt goed met de klanken. Zet je ze veel harder, dan duwt de begrenzer de rest op elke slag weg.
- **MUTE (SEL vasthouden):** de eerste vier toetsen van de onderste rij, F G A B, zetten BASS, CHORDS, LEAD en DRUMS stil of weer aan. Een
  toets die brandt, is een spoor dat je hoort. Het spoor loopt wel door. Na het aanzetten van de FM-1 staat alles weer aan.
  In de titelbalk staat het linkerstuk van het klavier: 1-4 op de bovenste rij kiest het spoor (blauw), F G A B eronder is MUTE (rood = je hoort het).
- **TAP TEMPO (SEL vasthouden):** tik op de laatste toets van de onderste rij, minstens twee keer.
- **SEND (HOME, dan SELECT):** KNOB 1-3 bepalen hoeveel BASS, CHORDS en LEAD naar de galm of delay gaan. AUTO (helemaal links) is zoals de
  klank het zelf zegt.
- **TRACKS (HOME, dan SELECT):** KNOB 1 kiest het spoor met het insert-effect (FX TRK), KNOB 2 de MIDI-stand, KNOB 3 een SETUP. KNOB 4 naar
  rechts laadt die SETUP.
- **Stemmen:** de sporen delen 8 stemmen. BASS en LEAD houden er altijd één. Is een combinatie te zwaar, dan verliest
  CHORDS als eerste stemmen.
- **Effecten:** het insert-effect werkt op één spoor (eerst LEAD). Ga op een ander spoor naar FX en draai KNOB 1 naar
  rechts: het effect komt naar dat spoor. Het staat ook als FX TRK op TRACKS. De soort galm of delay komt ook van
  dat spoor.
- **Per stap:** knopopnames, sound-locks en de kans per arp-stap horen ook bij dat spoor.
- Tempo, swing, toonladder en transponeren gelden voor alle sporen samen. BASS en CHORDS houden het tempo dat er is; een
  nieuwe klank op LEAD brengt zijn eigen tempo mee als er niets loopt.

### ROLL: noten tekenen
De FM-1 heeft twee rijen toetsen. De onderste rij heeft er 16 (F, G, A, B en zo verder), de bovenste rij 11 (de halve tonen).

Kies BASS, CHORDS of LEAD met SEL en druk op SEQ. Je ziet ROLL. Links staan 8 toonhoogten, de hoogste boven. De 16 kolommen zijn de
zestienden van één maat. De gekozen toonhoogte is rood, andere noten zijn blauw. Zachte noten (onder 100) zijn open.

| Bediening | Wat |
|---|---|
| onderste rij | stap 1 t/m 16: zet een noot op de gekozen toonhoogte, of haal hem weg |
| bovenste rij, toets 1-8 | kies een van de 8 toonhoogten in beeld, van laag naar hoog |
| OCT- / OCT+ | een octaaf lager of hoger |
| KNOB 1 | NOTE: de toonhoogte, het beeld schuift mee |
| KNOB 2, KNOB 3 | LEN en VELO: lengte (in zestienden) en kracht van nieuwe noten |
| KNOB 4 | de maat in beeld; voorbij de laatste maat kom je in het volgende patroon (A t/m P). Snel draaien: per heel patroon |
| toets van de onderste rij vasthouden + KNOB 1, 2 of 3 | alleen die noot verschuiven, langer of korter, harder of zachter |
| toets van de onderste rij vasthouden + PRESETS | CHANCE van die noot, 100% tot 10%, ook 75, 67, 33 en 25%: zie CHANCE. Op stap 1, voorbij 100%: TIE |
| SELECT | tweede pagina PATTERN: BARS (1, 2 of 4 maten), PLAY (speelt mee of niet), CLEAR (leegmaken, zie hieronder), COPY (naar rechts = de maat in beeld naar de volgende maat). Derde pagina COPY PATTERN: zie hieronder |
| SAVE | alles bewaren in een SETUP |
| PLAY | alles starten en stoppen |
| REC | noten inspelen: zie hieronder |

- Staat het ritme stil, dan hoor je elke noot die je kiest of zet. Loopt het, dan hoor je het patroon.
- Een patroon speelt alsof jij de toetsen indrukt. Staan ARP of CHORD aan, dan gaan de noten daar doorheen.
- Zonder song speelt het patroon dat je in beeld hebt. Kies je een ander, dan wisselt het op de volgende maat.
- Alleen de patronen horen? Zet DRUMS op MUTE.
- Op DRUMS is er geen ROLL. Loop je met SEL langs DRUMS, dan zie je daar GRID en daarna weer ROLL.
- Noten van dezelfde toonhoogte overlappen nooit: een noot stopt waar de volgende begint.
- Een kortere BARS gooit niets weg. Zet je hem weer langer, dan zijn de noten terug.
- COPY schrijft over de volgende maat heen en maakt het patroon zo nodig langer. Je ziet daarna de kopie.
- Staat er ED in de titel, dan is het patroon nog niet bewaard.
- Een patroon wissen gaat in twee stappen. Draai KNOB 3 (CLEAR) naar rechts: je ziet bijvoorbeeld `CLEAR A? SAVE = YES` en
  SAVE knippert snel. Druk op SAVE om te wissen. Elke andere knop, of vijf seconden wachten, laat alles staan.
- Een heel patroon kopiëren: kies op COPY PATTERN met KNOB 1 FROM, met KNOB 2 TO, en draai KNOB 3 naar rechts. Staat er USED,
  dan ligt er al iets op die plek en gaat de kopie eroverheen. Een letter tussen haakjes is een patroon zonder noten.

### ROLL: noten inspelen
1. Kies een spoor met SEL en druk op REC. Je ziet RECORD ROLL en de naam van het spoor.
2. Kies met KNOB 2 hoeveel maten je wilt (BARS).
3. Druk op REC. Je hoort vier tikken, daarna beginnen het ritme en de patronen.
4. Speel. Elke noot komt op de dichtstbijzijnde zestiende. Het patroon loopt rond en nieuwe noten komen erbij.
5. Druk op REC. De opname stopt en de muziek loopt door. Met PLAY stopt alles. De noten staan op ROLL.

Loopt het ritme al, dan neemt REC meteen op, zonder aftellen. Ga je tijdens het opnemen naar een andere pagina, dan stopt de
opname en loopt de muziek door. CLEAR (KNOB 3, dan SAVE) maakt het patroon leeg.

### SONG: een nummer bouwen
Een song is een lijst van hooguit 32 regels. Elke regel heeft een vakje voor DRUMS, BASS, CHRD (CHORDS) en LEAD. Maak eerst
een paar patronen op ROLL en houd dan SEQ een halve seconde vast.

| Bediening | Wat |
|---|---|
| KNOB 1 | LINE: de regel |
| SEL | het spoor, dus de kolom |
| KNOB 2 | PATT: `-` (stil), of een patroon A t/m P; bij DRUMS een ritme |
| KNOB 3 | MODE: naar links loopt het patroon door, naar rechts speelt het één keer (1x) |
| KNOB 4 | TIMES: hoe vaak de regel speelt, 1 tot 16 keer |
| PLAY | de song starten vanaf de gekozen regel, en stoppen |

- Een regel erbij: ga met KNOB 1 naar END en draai KNOB 2, 3 of 4 naar rechts. De nieuwe regel is een kopie van die erboven
  (de eerste krijgt patroon A van elk spoor met noten); draai daarna verder om hem te veranderen.
- De laatste regel weghalen: draai TIMES naar links voorbij x1. Andere regels: zie SONG EDIT.
- Een regel duurt zo lang als zijn langste patroon. Een korter patroon loopt rond; met 1x speelt het één keer en is het
  daarna stil tot de volgende regel. Een ritme van twee maten telt ook mee.
- Een lege regel duurt één maat. Een patroon zonder noten staat er roestbruin en tussen haakjes, zoals (B).
- Na de laatste regel begint de song opnieuw, stopt alles, of komt in LIVE het volgende nummer (END op SONG EDIT). De regel die speelt is rood.
- Staat CLOCK op MIDI en is SONG in beeld, dan start START van je andere apparaat de song vanaf de gekozen regel.
- Staat er ED in de titel, dan is de song nog niet bewaard. SAVE bewaart hem in een SETUP.
- Loopt het ritme al, dan begint de song op de volgende maat (NEXT BAR).
- PLAY op PATTERN geldt niet in de song: een patroon op een regel speelt altijd. MUTE werkt wel.
- Klanken, volumes en effecten zijn voor de hele song hetzelfde. Meespelen kan gewoon.
- Neem je op ROLL op terwijl de song speelt, dan stopt de song en lopen de patronen door.

SELECT opent de tweede pagina, SONG EDIT:

| Bediening | Wat |
|---|---|
| KNOB 1 | LINE: de regel |
| KNOB 2 naar rechts | COPY: een kopie van deze regel eronder |
| KNOB 3 naar rechts | DEL: deze regel weg |
| KNOB 4 | END: LOOP (opnieuw beginnen), STOP, of NEXT (in LIVE: door naar het volgende nummer; daarbuiten hetzelfde als LOOP) |

COPY en DEL doen het één keer per draai: wacht even voor je het nog eens doet.

De derde pagina is SET LIST: zie LIVE.

### LIVE: nummers achter elkaar spelen
Een nummer is een SETUP. In LIVE zet je het volgende klaar terwijl het huidige speelt. Op de maat neemt het nieuwe het over, zonder gat.

**De volgorde: SET LIST.** Houd SEQ vast (SONG) en draai SELECT twee tikken naar rechts.

| Bediening | Wat |
|---|---|
| KNOB 1 | LINE: de regel |
| KNOB 2 | SETUP: welke SETUP hier speelt. Op END naar rechts maakt een regel erbij |
| KNOB 3 | MOVE: de regel omhoog of omlaag |
| KNOB 4 naar rechts | DEL: de regel weg |

Er passen 32 regels in en een SETUP mag er vaker in staan. De lijst bewaart zichzelf zodra de muziek stilstaat en je naar een andere pagina gaat.
Laat je hem leeg, dan speelt LIVE je SETUPs op nummer.

**Aan en uit.** Houd GLO een halve seconde vast. Staat er nog werk open dat niet bewaard is, dan zie je `YOUR EDITS ARE NOT SAVED`.
Met SAVE bewaar je het eerst (houd daarna GLO weer vast). KNOB 4 één tik naar rechts gaat door naar LIVE zonder te bewaren. HOME gaat terug. Nog eens GLO vasthouden zet LIVE uit; de muziek loopt dan door.

Op het scherm staan NOW (wat er speelt, met de regel van de song; D1 tot D4 is een demosong) en NEXT (wat er komt). HOME brengt je hier altijd terug.

| Bediening | Wat |
|---|---|
| PLAY | starten. Stoppen: 0,5 s vasthouden, zodat het niet per ongeluk gebeurt |
| PRESETS | een ander nummer bij NEXT kiezen, ook een dat niet in de lijst staat |
| KNOB 4 naar rechts | klaarzetten: het nummer valt in aan het einde van de songregel, of zonder song aan het einde van het langste patroon |
| KNOB 4 nog eens naar rechts | het valt al op de volgende maat in |
| KNOB 4 naar links | toch niet |
| KNOB 1, KNOB 2 | CUTOFF en RESO van het gekozen spoor; op DRUMS LEVEL |
| KNOB 3 | SOUND: een andere klank voor het gekozen spoor; op DRUMS KIT: een ander drumstel. Patroon en ritme spelen door |
| REC | LOOP: de songregel blijft herhalen tot je nog eens op REC drukt. REC 0,5 s vasthouden: alleen deze maat herhalen |
| bovenste rij | de pads, van links naar rechts: FILL, STUTTER, KICK, SNARE, HATS, PERC, RANDOM, ORIGINAL, < PATT, PATT > en RESTART |
| SEL | het spoor; vasthouden is MIX, MUTE en TAP TEMPO, zoals altijd |
| SELECT | tweede pagina LIVE FX: zie hieronder |

- **RANDOM, < PATT en PATT >** zijn hier een zijstap. Tik je erop, dan duurt het één maat; houd je de toets vast, dan duurt het tot je loslaat.
  Daarna neemt je SETUP het op de maat weer over. Ze gaan over de drums: RANDOM husselt het ritme, PATT speelt het vorige of volgende ritme.
  BASS, CHORDS en LEAD spelen gewoon door.
- **LIVE FX** (SELECT) heeft andere knoppen; de rest blijft gelijk. KNOB 1 is FILTER, over alles wat je hoort: in het midden staat hij uit, naar
  links wordt de muziek doffer, naar rechts dunner. KNOB 2 is RESO: hoe scherp dat klinkt. KNOB 3 naar rechts is THROW: het gekozen spoor gaat
  één maat lang vol de galm of delay in en komt vanzelf terug. Draai je eerder nog eens, dan duurt het vanaf dat moment weer een maat. De drums hebben geen galm.
- **HOME** op de LIVE-pagina's zet FILTER weer in het midden, zodat je nooit vastzit in een dof geluid.
- **LOOP** staat in rood bij NOW. Een nummer dat je klaarzet, gaat voor: dat valt gewoon in.
- Een maat herhalen: een lange noot die eerder begon, wordt niet opnieuw aangeslagen.
- END op SONG EDIT bepaalt wat er na de laatste regel gebeurt. LOOP: opnieuw. STOP: het wordt stil en PLAY start het volgende nummer.
  NEXT: het volgende nummer valt vanzelf in; er staat AFTER THE SONG. Bij het laatste nummer staat END OF SET, dat speelt met LOOP en NEXT door.
- Op slot: SEQ, SAVE, het kiezen van een ander ritme en het opnemen van knopbewegingen (`LIVE: LOCKED`). Klanken, effecten, MIX en het
  tempo mag je veranderen. Dat geldt tot het volgende nummer; de bewaarde SETUP blijft zoals hij was.
- Bij een wissel stopt HOLD, en noten van het oude nummer worden losgelaten. Galm en delay klinken uit, tenzij het nieuwe nummer een ander effect gebruikt.

### Een SETUP bewaren
Een SETUP is alles van de sporen samen: de drie klanken met je bewerkingen, alle patronen, de song, het drumstel, het ritme, MIX, MUTE, SEND,
FX TRK, tempo, swing, toonladder, transponeren en octaven. Er zijn er 20.

1. Houd SAVE een halve seconde vast. Op SEND, TRACKS, MIX, ROLL en SONG is kort drukken genoeg. Je ziet SETUP en een nummer.
2. Kies met PRESETS een ander nummer als je dat wilt. In rood staat USED als er al iets staat.
3. Druk nog eens op SAVE om te bewaren. Je ziet SETUP met het nummer en WRITTEN. KNOB 4 naar rechts laadt juist, HOME gaat terug.

Knippert SAVE rustig, dan is er werk dat nog niet bewaard is. Dat is alleen een herinnering; het stopt als je bewaart.

In een SETUP passen ongeveer 1900 noten: acht volle patronen (64 noten) per spoor, of alle zestien met tot 40 noten elk. Zijn het er
meer, dan zie je bijvoorbeeld `57 NOTES TOO MANY`. Er wordt dan niets bewaard en wat er stond blijft staan. Wis een patroon of haal
noten weg en probeer het opnieuw.

Laden: houd SAVE vast, kies het nummer met PRESETS en draai KNOB 4 naar rechts. Op TRACKS kan het met KNOB 3 en 4. HOLD gaat dan uit.
Is er werk dat nergens bewaard is, dan zie je eerst bijvoorbeeld `LOAD 3?` en YOUR EDITS ARE NOT SAVED. Draai KNOB 4 nog eens naar rechts om
toch te laden (laat hem eerst even los, de rest van dezelfde draai telt niet). SAVE gaat naar de SETUP waar je in werkte, om eerst te
bewaren. HOME, elke andere knop of tien seconden wachten laat alles staan.

Leeg beginnen: kies op dezelfde manier een nummer waar EMPTY staat en draai KNOB 4 naar rechts. Alle patronen en de song zijn dan
leeg; de klanken, MIX en het tempo blijven staan.

Loopt de muziek, dan staat er `SETUP 3 IS READY` en valt de SETUP in aan het einde van de songregel of het langste patroon. Nog eens laden: op
de volgende maat. KNOB 4 naar links op dezelfde pagina: toch niet.

Een aangepast drumstel uit een
SETUP komt op de plek SU, zodat je eigen K1 en K2 blijven. Een ritme of arpeggio staat als nummer in de SETUP. Heb
je er een bewerkt en niet apart bewaard, dan gaat die bewerking mee. Er is plaats voor één bewerking tegelijk: ga je op GRID een ander
ritme of arpeggio veranderen, dan zie je eerst `d01 HAS EDITS, NOT SAVED`. KNOB 4 naar rechts gaat door, en die bewerking is dan weg. Wil je hem houden: HOME, kies d01, en SAVE op GRID. Wat je per stap instelt (knopbewegingen, sound-locks, kans, ratchets) gaat ook mee.

### Een eigen beat bewaren
1. Kies op DRUMS met PRESETS een beat en verander hem op GRID, of neem er een op met RECORD. Helemaal zelf beginnen kan ook: kies een U-nummer waar EMPTY staat.
2. Druk op GRID of RECORD op SAVE. Je ziet WRITE RHYTHM STYLE, COPY en het eerste lege nummer, bijvoorbeeld U01.
3. Druk nog eens op SAVE. Je ziet WRITTEN TO U01.

Een nummer leegmaken: kies het, druk op GRID op SAVE, draai KNOB 1 naar rechts (NEW: EMPTY) en druk op SAVE.
Een beat van een d-nummer naar een U-nummer: SAVE op GRID, KNOB 2 naar rechts tot MOVE, dan SAVE. Een song of SETUP die het
d-nummer gebruikt, speelt daarna weer de ingebouwde beat. Er is plaats voor 88 eigen beats, die op d-nummers tellen mee. Tot 6 instrumenten per beat passen ze altijd alle 88 (de ingebouwde
hebben er gemiddeld 4 of 5). Hele volle beats nemen meer ruimte: met 10 instrumenten per beat passen er ongeveer 59. FREE toont hoeveel er zeker nog bij kunnen. Past het niet, dan zie je `NO ROOM: NOT SAVED` en blijft alles zoals het was.
Voor 24 eigen arpeggio's blijft altijd ruimte (tot 9 noten per arpeggio).
Een SETUP onthoudt het nummer: verander je U01 later, dan klinkt elke SETUP met U01 anders.

### Een klank bewaren
1. Druk op SAVE. Je ziet WRITE en een USER-plek.
2. Kies met PRESETS een andere plek als je dat wilt.
3. Druk nog eens op SAVE. Je ziet WRITTEN TO met het nummer. HOME annuleert.

De naam van een USER-klank volgt uit de instellingen, bijvoorbeeld SAW LPF. De ingebouwde klanken worden nooit
overschreven.

### Akkoorden en arpeggio's
Op de pagina ARP + CHORD (ARP vasthouden, dan SELECT) zet je CHORD aan en kies je met FORM een akkoord. De toets die je speelt is
altijd de grondtoon. De titel toont de naam van het akkoord, bijvoorbeeld CHORD 18 MIN7.

| Akkoord | Soort | | Arpeggio | Soort |
|---|---|---|---|---|
| 01-08 | basis | | 01-08 | loopjes |
| 09-16 | met bas of wijd | | 09-16 | gebroken akkoorden |
| 17-24 | septiemakkoorden | | 17-24 | syncopen |
| 25-32 | none-akkoorden | | 25-32 | bas met akkoord |
| 33-40 | kleuren | | 33-40 | akkoordritmes |
| 41-48 | stabs en kale liggingen | | 41-48 | triolen en oneven maten |
| 49-56 | kwarten, kwinten, clusters | | 49-56 | lange patronen |
| 57-64 | zwaar met lage bas | | 57-64 | ritmisch en rustig |

### Demosongs
N434 heeft vier nummers aan boord. Ze zitten in de firmware zelf, dus ze kosten geen van je 20 SETUPs. Het zijn hele SETUPs: kijk erin, verander ze, maak ze van jezelf.

1. Houd SAVE een halve seconde vast en draai PRESETS naar links, voorbij SETUP 1. Je ziet DEMO 4, DEMO 3, DEMO 2 en DEMO 1.
2. Draai KNOB 4 naar rechts. De demo is geladen en je staat op SONG.
3. Druk op PLAY. Met SEQ bekijk je de patronen, GRID en de rest terwijl hij speelt.
4. Iets veranderd? Houd SAVE vast: N434 stelt de eerste lege SETUP voor. Druk nog eens op SAVE om hem daar te bewaren. De demo zelf blijft zoals hij was (`DEMO: READ ONLY`).

| Demo | Stijl | Kijk naar |
|---|---|---|
| 1 | ambient, 60 BPM, vijf minuten | GRID ARP op LEAD: elke stap heeft een eigen CHANCE. Regels met x2 spelen twee keer hetzelfde en klinken toch anders. Regen: een ritme met kleine kansen |
| 2 | drum-'n-bass, 172 BPM | MOTION beweegt per stap het filter van de bas. De akkoorden op CHORDS worden vastgehouden en ARP speelt ze |
| 3 | hiphop, 90 BPM | GROOVE: STUM, met BASS iets te laat. MOTION op de elektrische piano, kleine drumslagen met een CHANCE |
| 4 | verdwaalde satelliet, 100 BPM | GRID: andere klanken op sommige stappen van één spoor. ARP op BASS beweegt het filter, niet de toonhoogte, vijf stappen tegen vier. Drums met 3, 5, 7 en 9 slagen over 16 stappen |

Voor LIVE, de SET LIST, de back-up of een MIDI-bestand moet je een demo eerst als SETUP bewaren.

### Effecten
Op de pagina INS-FX (FX) kies je met TYPE een effect. Het gaat dan vanzelf aan, met standen waarbij je het goed hoort. Draai
je terug, dan krijg je de standen terug die je bij dat effect had.

### Ritme, grid en pads
- RHYTHM (op DRUMS: HOME): SET kiest het drumstel K1-K4, STYLE het ritme: 01-88 ingebouwd, U01-U88 van jezelf. K1 en K2 kun je aanpassen en bewaren.
- GRID: de toetsen van de onderste rij zijn de stappen. Houd een stap vast en draai aan een knop om hem een eigen waarde te geven.
- Wat je op GRID ziet: een vol rood blokje is een harde slag (VELO 100 of meer), een rood blokje met een licht hart een zachtere.
  Een puntje is een lege stap en grijze blokjes horen bij een instrument dat stil staat. De lichte balk is de stap die nu speelt.
  Een blauw streepje boven een stap: die heeft een eigen waarde, kans of ratchet.
- PADS (GLO, dan SELECT): de bovenste rij toetsen zijn live-knoppen, zoals FILL, STUTTER en mutes. De onderste rij speelt de klank.
- Op GRID, een stap die je vasthoudt: KNOB 1-4 zetten een waarde vast, PRESETS is CHANCE, ALGORITHM RATCHET en SELECT een andere klank voor die stap.
- Op GRID van DRUMS zijn de eerste acht toetsen van de bovenste rij de drums, in de volgorde van de regels. Tik er een aan: die drum is stil, of weer terug. Houd hem een halve
  seconde vast en laat los: SOLO, alleen die drum. Nog een keer en alles is terug.
- **EUCLID, slagen gelijk verdeeld:** houd zo'n toets vast en draai aan PRESETS voor het aantal slagen. Met 4 over 16 stappen staan ze op 1, 5, 9 en 13. Houd de toets vast en draai
  aan ALGORITHM: ze schuiven samen een stap op. De titelbalk laat het zien, bijvoorbeeld `EUCLID 5/16 +2`. Het vervangt wat er op die regel stond. Op de computer heet het Spread evenly.
- PERFORM (GLO): transponeren, swing en een toonladder. SCALE = COLNDI speelt de Colundi-reeks.

### GROOVE: los van de maat
GLO, dan SELECT twee klikken naar rechts. Je patronen blijven zoals ze zijn; alleen het moment waarop de noten klinken verschuift een beetje.
Daardoor gaat een beat achterover hangen of struikelen, bijvoorbeeld voor hiphop.

| Bediening | Wat |
|---|---|
| KNOB 1 | FEEL. OFF: recht. LAID: laid back, alles behalve de kick hangt iets. LAZY: de snare komt laat. STUM: stumble, ongelijk, kick en snare zijn het niet eens |
| KNOB 2 | AMOUNT: hoeveel van die FEEL |
| KNOB 3 | LATE: hoe ver het gekozen spoor achter de maat hangt, 0 tot 12. Een zestiende is 24 van deze stapjes. SEL kiest het spoor, ook DRUMS |
| KNOB 4 | HUMAN: kleine verschillen in tijd en in kracht, nooit twee keer hetzelfde |

- **Een beat waar je op knikt:** FEEL op STUM, AMOUNT 100%, LATE 5 op BASS, een beetje HUMAN en SWING uit.
- SWING werkt samen met FEEL. Het geldt voor drums, patronen en arpeggio's; wat je zelf speelt, klinkt meteen.
- GROOVE gaat mee in een SETUP en in een MIDI-bestand. SETUPs van voor v1.8.0 spelen recht, zoals ze deden.

### TIE: een noot die doorklinkt in het volgende patroon
Een noot stopt waar zijn patroon ophoudt. Met TIE klinkt hij door in het volgende patroon, of in de volgende ronde van hetzelfde patroon.

De snelle manier: houd de stap van de noot vast en draai KNOB 2 naar rechts. Aan het einde van het patroon stopt de noot even. Draai je dan verder, dan
loopt hij door in de volgende letter: in de titel staat `TIE > B LEN 1`, en verder draaien maakt hem daar langer. Draai je terug, dan is B weer zoals
toen je de stap indrukte. De volgende letter komt alleen echt daarna als jij dat zo kiest, bijvoorbeeld in SONG.

Met de hand, voor een ander patroon of voor een patroon dat zichzelf herhaalt:

1. Teken de noot tot aan het einde van het eerste patroon.
2. Zet dezelfde toonhoogte op stap 1 van het patroon dat volgt. Herhaalt het patroon zichzelf, dan is dat zijn eigen stap 1.
3. Houd daar stap 1 vast en draai PRESETS naar rechts, voorbij 100%. In de titel staat `STEP 1 TIE` en de noot krijgt links een klein staartje.

De noot wordt dan niet opnieuw aangeslagen: het blijft één lange noot, ook over de regels van een song heen. Klinkt die toonhoogte op dat moment niet,
bijvoorbeeld in de eerste ronde, dan begint hij gewoon. Bij een akkoord krijgt elke noot zijn eigen TIE; in één keer kan het op het tabblad Piano roll van
`n434.html`: kies de noten en klik op Tie, of druk op T. TIE bestaat alleen op de eerste stap: verderop in een patroon teken je gewoon een langere noot.

### CHANCE: nooit helemaal hetzelfde
Een noot of stap kan een kans krijgen: hoe vaak hij speelt als hij aan de beurt is. 100% is altijd, 30% ongeveer drie van de tien keer. N434 gooit
elke ronde opnieuw de dobbelsteen, dus een kort patroon blijft vanzelf veranderen. Dat heet generatieve muziek; veel ambient wordt zo gemaakt.

- **Een noot op ROLL:** houd zijn stap op de onderste rij vast en draai aan PRESETS. In de titel staat bijvoorbeeld `STEP 5 CHANCE 60%`. Het geldt alleen voor de
  gekozen toonhoogte, dus elke noot van een akkoord kan een eigen kans hebben. Een noot met een kans is in plakjes getekend.
- **Een stap van de drums op GRID:** net zo. Het geldt voor alle drums op die stap. Een blauw streepje boven de stap laat het zien.
- **Een stap van het arpeggio op GRID ARP:** net zo, alleen op het spoor dat FX TRK is.
- **Op de computer:** op het tabblad Piano roll van `n434.html` stel je het in voor de noten die je kiest, met een voorbeeld om te laden.
- Naast de tientallen zijn er 75, 67, 33 en 25%: drie van de vier, twee van de drie, één van de drie, één van de vier.

Probeer dit voor ambient: één of twee lange, lage noten op 100%, de bodem. Daarboven meer noten dan je nodig hebt, uit één toonladder, op 20 tot 60%. Een
trage klank met een lange release en veel galm. Jij kiest welke noten mogen komen, het toeval kiest wanneer. Voor een beat laat je de noten die hem dragen
op 100% en geef je alleen de kleine noten ertussen een kans.

### Klanken
De klanken staan per soort bij elkaar. Wil je er een aanpassen, bewaar hem dan met SAVE op een USER-plek: de ingebouwde klank blijft zoals hij is.

**001-011 Arpeggio's en loopjes**

- 001 CHORD ARP, 002 ARP+CHORD, 003 TRIPLET ARP, 004 ARP FILTER, 005 BASS ARP, 006 GLINT ARP, 007 DUSK ARP, 008 BELL LOOP, 009 HAPPY ARP, 010 RUSH ARP, 011 MAD ARP

**012-046 Bassen**

- Diep en rond: 012 SUB BASS, 013 SUB PLUCK, 014 JUNGLE SUB, 015 BOOM BASS, 016 ECHO BASS, 017 ROUND BASS, 018 FRETLESS, 019 DUSTY BASS
- Geplukt en dansbaar: 020 PICK BASS, 021 RUBBER BASS, 022 FM SLAP, 023 CHIME BASS, 024 PROG BASS, 025 OCTAVE BASS, 026 OFFBEAT BASS, 027 BOUNCE BASS, 028 TRIBE BASS, 029 DONK
- Ruig: 030 HOLLOW BASS, 031 DIRTY REESE, 032 FUZZ BASS, 033 CRUNCH BASS, 034 GLITCH BASS
- Wobble en growl: 035 SINE WOBBLE, 036 HALF WOBBLE, 037 TRIPLET WOB, 038 NEURO WOB, 039 SNARL BASS, 040 MID GROWL, 041 FM GROWL
- Acid: 042 SOFT ACID, 043 SQUELCH BASS, 044 WAH ACID, 045 ACID JUMP, 046 ACID DIST

**047-072 Leads**

- Zacht: 047 WHISTLE, 048 AIR FLUTE, 049 HAZE LEAD, 050 NIGHT LEAD, 051 GLIDE SQUARE, 052 SOLO BRASS
- Eigenzinnig en pratend: 053 LOFI LEAD, 054 TRACKER LD, 055 CHIP LEAD, 056 QUIRK LEAD, 057 WAH LEAD, 058 TALK WAH, 059 ROBOT VOWEL
- Acid: 060 SQUELCH LD, 061 ACID SCREAM
- Groot: 062 FAT MONO LD, 063 FIFTH LEAD, 064 SYNC LEAD, 065 TRANCE LEAD, 066 CHEER LEAD
- Rave: 067 BREAK RIFF, 068 TOY RAVE, 069 ALARM LEAD, 070 HOOVER, 071 HOOVER HOOT, 072 GABBER LEAD

**073-101 Pads en strijkers**

- Strijkers: 073 WARM STRING, 074 PWM STRINGS, 075 TAPE STRING, 076 SAD STRINGS, 077 DX STRINGS, 078 RAVE STRINGS
- Warm: 079 CALM SQUARE, 080 TWIN SQUARE, 081 SLOW PAD, 082 BALLOON PAD, 083 SUNDOWN PAD, 084 PHASE PAD, 085 BRASS SWELL, 086 DEEP SWELL, 087 DEEP DARK
- Breed en koor: 088 SUPERSAW, 089 RAVE PAD, 090 CHOIR AAH, 091 VHS CHOIR
- Ijl: 092 SPECTRUM, 093 SHIMMER, 094 CLOUDS PAD, 095 GLASS PAD, 096 FROZEN PAD
- Bewegend: 097 FLUTTER PAD, 098 REVERSE PAD, 099 STEP PAD, 100 SLICE PAD, 101 PUMP PAD

**102-111 Toetsen en orgels**

- Piano: 102 JAZZ EP, 103 REED EP, 104 SOFT KEYS, 105 HOUSE PIANO, 106 RAVE PIANO
- Orgel: 107 RICHARD, 108 DRAWBAR, 109 REED ORGAN, 110 FUZZ ORGAN, 111 PIPE ORGAN

**112-131 Plucks en bellen**

- Snaren en staven: 112 NYLON, 113 HARP, 114 KALIMBA, 115 MARIMBA, 116 VIBES
- Bellen: 117 MUSIC BOX, 118 GLASS KEYS, 119 GLIMMER, 120 RAIN BELL, 121 RING BELL, 122 CRUSH BELL, 123 WIRE BELL, 124 CUT GLASS, 125 CLOCKWORK
- Plucks: 126 FM PLUCK, 127 TRANCE PLUCK, 128 BROKEN PLUCK, 129 DRILL PLUCK, 130 BLEEP, 131 DUB BLIP

**132-147 Stabs en akkoorden**

- Zacht en house: 132 ORGAN STAB, 133 GARAGE CHORD, 134 DETROIT CHRD, 135 DUB STAB, 136 MIST CHORD, 137 DISCO STAB, 138 BRASS STAB, 139 CHIP STAB
- Hard en rave: 140 TECHNO STAB, 141 CHOP CHORD, 142 MINOR HIT, 143 BIGBEAT STAB, 144 RAVE STAB, 145 HOOVER STAB, 146 HARDCORE SAW, 147 HARD STAB

**148-160 Drums, effecten en drones**

- Slagwerk: 148 GABBER KICK, 149 SYNTH TOM, 150 NOISE SNARE, 151 ZAP
- Effecten: 152 SUB DROP, 153 DOWN SWEEP, 154 RISE SWEEP, 155 FILTERSWEEP, 156 SIREN, 157 BUBBLES
- Drones: 158 WIND, 159 OCEAN, 160 CLIFF DRONE

### MIDI
N434 werkt via USB en via de TRS-ingang. Bank select 0/0 met program change kiest de klanken 001-128, 0/2 kiest
129-160 en 0/1 de USER-plekken.

Op TRACKS staat MIDI gewoonlijk op SEL: alles gaat naar het gekozen spoor. Met MULTI heeft elk spoor zijn eigen kanaal:
1 BASS, 2 CHORDS, 3 LEAD en 10 DRUMS (alleen noten). Noten, pedaal, bend, modwiel, controllers en program change gelden dan
per kanaal, en CC 7 is het volume op MIX. De eigen toetsen sturen op het kanaal van het gekozen spoor; op DRUMS sturen ze niets.

### Patronen, ritmes, song en set list op de computer

Op `n434.html` staan een grote ROLL, GRID, SONG en SET LIST. Sluit de FM-1 aan met USB, open de pagina in Chrome of Edge en klik op Connect.

- **Piano roll:** kies BASS, CHORDS of LEAD en een patroon A-P. Klik voor een noot en sleep om hem langer te maken. Sleep een noot om hem te
  verplaatsen, of aan het rechter uiteinde voor de lengte. Rechts klikken haalt hem weg. Met Shift en slepen kies je er meer tegelijk.
- Met Chance kies je hoe vaak de gekozen noten spelen. De **i** ernaast legt het uit, met een ambient-voorbeeld dat je kunt laden en met Undo weer weghaalt.
- Elke verandering staat meteen op de FM-1, ook terwijl de muziek loopt. Bewaren: kies onder het raster een SETUP en klik op Save. Alles gaat mee: klanken, patronen, song en mix. Staat er al iets in, dan moet je nog eens klikken. SAVE vasthouden op de FM-1 kan ook. Tijdens het bewaren is het even stil; stop de muziek eerst als dat stoort.
- Verander je hetzelfde patroon op de FM-1, dan laat de pagina dat zien. Zij schrijft nooit over iets heen dat ze nog niet gezien heeft.
- **Drum grid:** kies een ritme, of een leeg U-nummer om zelf te beginnen. Klik voor een slag, nog eens om hem weg te halen, en sleep over een rij voor meer.
  New row zet er een drum bij. Spread evenly verdeelt een aantal slagen gelijk over de rij. Een ingebouwd ritme raak je nooit kwijt: je werkt op een kopie.
- Met Store bewaar je het ritme op U01 tot en met U88. De FM-1 heeft plaats voor één ritme dat veranderd en nog niet bewaard is. Vergeet je het, dan vraagt de
  pagina wat ermee moet gebeuren. Chance en Hits, de onderste twee rijen, gelden voor de hele stap, in elk ritme.
- **Song:** elke regel zegt welk ritme en welke patronen samen spelen, en hoe vaak. Klik een plek aan en kies boven de tabel wat daar speelt, of typ A tot en
  met P. Sleep een regel aan zijn nummer naar een andere plek. Loop laat een korter patroon rondgaan, 1x speelt het één keer.
- Dubbelklik op een regelnummer om vanaf daar te spelen. Loopt de muziek al, dan gebeurt dat op de volgende maat. Een verandering in de song telt vanaf de
  volgende keer dat die regel aan de beurt is.
- **Set list:** klik op een SETUP om hem toe te voegen en sleep de regels in de goede volgorde. De lijst wordt bewaard als de muziek stilstaat en
  SET LIST niet in beeld is op de FM-1.
- In LIVE kun je op deze vier alleen kijken. Tijdens opnemen kun je alleen de set list veranderen.
- Alles kan ook met alleen het toetsenbord. De toetsen staan op de pagina, onder How it works.

### Live spelen met een groot scherm: Cockpit (beta)

Het tabblad Cockpit van `n434.html` toont alles om live te spelen op één scherm. Wat je op de pagina doet, zie je op de FM-1, en andersom. Wie het
laatst iets verandert, wint.

- **Zwarte balk:** het nummer dat speelt, met de regel of het patroon en de zestienden als lampjes, en het nummer dat hierna komt. LIVE zet LIVE aan of uit.
  Play start. In LIVE houd je hem een halve seconde vast om te stoppen, net als op de FM-1. Ready is KNOB 4 naar rechts: één keer voor het einde van de regel
  of het patroon, nog eens voor de volgende maat. Call off blaast het af. Loop line en Loop bar zijn REC in LIVE.
- **Mix:** per spoor een fader, een meter en MUTE. Een fader gaat met je vinger mee vanaf waar hij staat en springt dus niet. De naam van een spoor kiest dat
  spoor voor de knoppen en toetsen van de FM-1. Met - en + verander je het tempo.
- **Pads:** de bovenste rij van PADS en LIVE. FILL en STUTTER werken zolang je ze vasthoudt, in LIVE geldt dat ook voor RANDOM en PATT.
- **Next number:** in LIVE de nummers in de volgorde van de set list. Rood speelt nu, oranje komt hierna.
- **Live FX:** sleep de rode stip. Naar links wordt het doffer, naar rechts dunner, naar boven scherper. Filter off zet het uit. Throw gooit een spoor een maat
  lang in de galm of echo. Het filter werkt alleen in LIVE, net als op de FM-1.
- **Groove:** de feel, hoeveel, hoe laat elk spoor is, en HUMAN.
- **FM-1 screen** klapt het scherm van de FM-1 open. Dat stuurt veel gegevens; klap het dicht als de rest traag reageert.
- **Full screen** laat al het andere weg, handig op een tablet of kleine laptop.

Is je werk niet bewaard en zet je LIVE aan, dan komt de vraag op de FM-1: SAVE bewaart het, KNOB 4 naar rechts gaat door zonder bewaren. Gaat de kabel eruit
of sluit je de pagina, dan speelt de muziek door en laat de FM-1 een vastgehouden pad na een seconde los. Bewaren doe je op de FM-1.

CPU boven Mix is de hoogste waarde van de laatste drie seconden. Boven 96% laat N434 een stem vallen, zodat het geluid niet kraakt.

Je hebt een browser met Web MIDI nodig: Chrome of Edge op een computer. Safari op een iPad heeft het niet. Op een Android-tablet werkt het
nog niet: Chrome heeft daar wel Web MIDI, maar weigerde het in onze test.

### MIDI-bestanden maken
Met `n434-midi.html` maak je van een SETUP een MIDI-bestand, om in je muziekprogramma verder te werken. De pagina leest alleen: op de FM-1
verandert niets.

1. Bewaar je nummer in een SETUP en zet de muziek stil.
2. Open `n434-midi.html` in Chrome of Edge, sluit de FM-1 met USB aan en klik op Connect. Een back-upbestand van v1.5 of nieuwer kiezen kan ook.
3. Klik bij de SETUP op MIDI file. Het bestand staat in je map Downloads.
4. Sleep het in je muziekprogramma.

- Het bestand heeft het tempo en een spoor voor DRUMS (kanaal 10), BASS (1), CHORDS (2) en LEAD (3). Arpeggio's en akkoorden staan er als losse noten in.
- Een song staat er één keer in, met een markering per regel. Zonder song staan alle patronen achter elkaar.
- Speelt een spoor met knopbewegingen, dan staan die erin als controllers.
- Een eigen klank of effect zit niet in een MIDI-bestand: kies die in je muziekprogramma.
- Staat SCALE op COLNDI, dan krijgt elke noot de dichtstbijzijnde gewone toon. Het klinkt daar dus iets anders.
- Een arpeggio met duur Ft1 of Ft2 beweegt het filter; daarvan komen alleen de aangehouden noten mee.
- Noten en stappen met een kans vallen bij elk bestand anders, net als op de FM-1. GROOVE zit ook in het bestand; met Without swing and groove laat je beide weg.

### Back-up
Open `n434-backup.html` in Chrome of Edge, sluit de FM-1 met USB aan en klik op Connect. Daarna maak je een back-up
of zet je er een terug. USER-klanken, eigen patronen, SETUPs en de SET LIST gaan allemaal mee.

Met **Erase** op die pagina wis je wat je aanvinkt: SETUPs, eigen klanken, eigen ritmes, eigen arpeggio's, K1 en K2, de SET LIST of de instellingen.
Met **Everything** wordt N434 weer als nieuw. Gebruikt iets dat blijft staan wat je wist, dan zegt de pagina dat erbij. De pagina bewaart eerst een back-up (kijk of hij in je map Downloads staat) en
vraagt dan of je het zeker weet. Wis je de instellingen, dan gaan K1, K2 en de SET LIST mee.
De ingebouwde klanken en ritmes blijven. Valt de kabel of de stroom halverwege weg, zet de FM-1 dan uit en aan en doe het nog eens. Met de
back-up zet je alles terug.

### Oud en nieuw door elkaar
Wat je met v1.8.0 of later maakt, blijft in elke latere versie werken, precies zoals het was. Andersom laat een oudere versie met rust wat hij niet kan lezen:
op de FM-1 staat dan `NEEDS NEWER N434`. Hij laadt het niet en schrijft er nooit overheen. De back-uppagina weigert een back-up van een nieuwere versie dan
die op de FM-1. Installeer de nieuwere versie en alles is er weer. Alleen de instellingen zijn anders: daarvan gebruikt een oudere versie het deel dat hij kent.
Versies onder 1.8.0 worden niet ondersteund.

## Huisregels

- Teksten op het apparaat, de code en het commentaar zijn Engels.
- Eigen werk en werk van anderen staan apart; HERKOMST.txt wordt bij elke versie bijgewerkt.
- Wat bewaard is, blijft leesbaar: de regels staan in docs/N434-DATA.md, en `make pages` bewaakt ze met een back-up van v1.8.0.
- Drums worden berekend. Er zitten geen samples van anderen in.
- Na elke wijziging draaien `make test`, `make check`, `make pages` (de webpagina's) en de vaste testset `sh tools/n434/ijk.sh vergelijk`.

## Installatie

1. Maak eerst een back-up van wat er nu op je FM-1 staat, met het hulpmiddel van die firmware. N434 gebruikt dezelfde
   opslag als andere firmware op basis van Dinghy, en ook een deel van de plek waar de officiële firmware zijn
   fabrieksklanken heeft. Die krijg je alleen terug met een back-up van het hele geheugen (met M-Flasher) van daarvoor.
2. Neem het `.fwsc`-bestand van een release, of bouw het zelf met `./build.sh` (het resultaat is `build/n434.fwsc`).
3. Sluit de FM-1 met USB aan en installeer N434 vanaf de Firmware Hub (thefirmwarehub.com), of het bestand met
   `python3 tools/fm1_install.py` en de naam van het bestand.
4. De FM-1 start opnieuw op en toont N434 met het versienummer.

Start hij niet, houd dan OCT- ingedrukt bij het aanzetten. Dan start alleen het updateprogramma en kun je opnieuw
installeren. Installeren is op eigen risico.

## Geschiedenis

- **v1.10.1**: nieuwe beelden bij het opstarten.
- **v1.10.0**: Cockpit (beta) op n434.html.
- **v1.9.0**: SONG en GRID op n434.html.
- **v1.8.0**: n434.html met klanken, pianoroll en set list, GROOVE, CHANCE per noot, TIE, LIVE FX en vier demosongs.
- **v1.7.1**: opgeruimd, minder rekenwerk met dezelfde klank, en alles wat je bewaart kan tegen stroomuitval.
- **v1.7.0**: LIVE met SET LIST, PLAY en REC als op andere apparaten, MIDI-bestanden, en alles per stap in de SETUP.
- **v1.6.0**: zestien patronen per spoor.
- **v1.5.1**: opgeruimd, meer vrij werkgeheugen, FX NOW ON langer in beeld.
- **v1.5.0**: 20 SETUPs, eigen beats op U01-U88, en bewaren dat tegen stroomuitval kan.
- **v1.4.0**: kortere routes (SEQ, GLO, SEL, SAVE) en geen werk meer kwijt bij wisselen, laden en herstarten.
- **v1.3.1**: wisselen van effect zonder klik, stabiel tempo met een MIDI-klok, bevestiging bij het wissen van MOTION.
- **v1.3.0**: SONG met regels per spoor, vier patronen per spoor, bewaard in de SETUP.
- **v1.2.1**: 61 nieuwe klanken (160 in totaal) en een nieuwe, logische volgorde. PWM-klanken zonder tikjes.
- **v1.2.0**: ROLL, een pianoroll per spoor: tekenen, inspelen en bewaren in een SETUP. MIX onder HOME.
- **v1.1.0**: sporen, MIX, MUTE, SEND, SETUPs, MIDI per spoor, Engelse klanknamen.
- **v1.0.0**: eerste versie.
