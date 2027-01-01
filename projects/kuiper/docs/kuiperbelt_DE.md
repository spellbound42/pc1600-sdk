# SHARP PC-1600 "Kuiper Belt" [(by spellbound)]{.by}

Weltraum-Shooter in 5 Etappen

::: {.shots}
![Das Titelbild](images/title.png)

![Bei Haumea: Steine, Eis und ein Ufo](images/game.png)
:::

Man fliegt sein Schiff durch den Kuipergürtel, von Neptun hinaus bis Eris. Mit Drehen, Schub und Schüssen geht es
durch treibende Asteroiden aus Stein, Eis und Eisen, dazu kommen Ufos und Jäger. Was den
Bildschirm verlässt, kommt auf der anderen Seite zurück.

| | |
|---|---|
| Start | `BLOAD"__:KUIPER.BIN"`, von jedem Gerät, auch `COM1:`. Das Spiel startet sofort |
| Erneuter Start | `CALL &C0C5` |
| Benötigt | nichts. Optional: Gamepad an einem MEP r4, siehe 5 |

> **WICHTIG**
>
> `BLOAD` und `CALL` können ein BASIC-Programm im Speicher überschreiben. Vorher sichern.

## 1 Bildschirme und Tasten

::: {.shots}
![Startbildschirm: Etappe und Bestwert](images/select.png)

![Nach einer Etappe: Punkte, Schiffe, nächste Etappe](images/stage.png)
:::

| Taste | Startbildschirm | Spiel | Nach einer Etappe, Spielende |
|-------|-----------------|-------|------------------------------|
| 4, 6 | Unter den erreichten Etappen wählen | Nach links, rechts drehen | |
| Links, Rechts | Wie 4, 6 | | |
| 8 | | Schub in Richtung der Nase | |
| SPACE | | Schießen, ein Schuss je Tastendruck | |
| ENTER | Spiel starten | | Weiter |
| BREAK | Ende, zurück zu BASIC | Aufgeben, zurück zum Startbildschirm | Zurück zum Startbildschirm |
| P | | Pause | |
| S | Ton aus, ein | Ton aus, ein | |

Antippen von 4 oder 6 dreht ein wenig, zum Zielen, gedrückt halten dreht schnell. Nach der letzten Etappe überspringt BREAK den
Flug aus dem Gürtel.

Aus dem Titelbild und aus einer Pause geht es mit jeder Taste weiter. Nur BREAK führt zurück: aus dem Titelbild zu BASIC, aus
der Pause zum Startbildschirm.

Nach einer Etappe, am Ende eines Spiels und in der Pause reagiert das Spiel in der ersten Sekunde auf keine Taste. So
überspringt Dauerfeuer den Bildschirm nicht.

Nach `BEEP OFF` in BASIC startet das Spiel ohne Ton, S schaltet ihn ein.

## 2 Regeln {.newpage}

- Ein Spiel beginnt mit 3 Schiffen und 0 Punkten. Oben links stehen die Punkte, oben rechts die Reserve-Schiffe.
- Jede Etappe hat 3 Wellen. Sind alle Asteroiden einer Welle weg, treibt von der Seite die nächste herein.
- Ein Asteroid, ein Schuss oder ein Gegner kostet ein Schiff. Die Asteroiden bleiben, und in der Mitte erscheint ein
  neues Schiff. Es blinkt und ist 3 Sekunden lang sicher, kann aber schon fliegen und schießen.
- Eine Etappe ohne verlorenes Schiff bringt ein weiteres, bis höchstens 5. Der Bildschirm nach der Etappe zeigt es
  getrennt an: `3+1`.
- Nach Eris ist das Schiff durch den Gürtel. Jedes übrige Schiff bringt Punkte, und das Spiel geht bei Neptun mit
  denselben Punkten und Schiffen weiter.

Das Spiel merkt sich die erreichten Etappen und den Bestwert, solange es im Speicher bleibt, auch nach BREAK,
erneutem `CALL &C0C5` oder dem Ausschalten. Ein neues `BLOAD` beginnt mit Neptun.

| Ereignis | Punkte |
|----------|--------|
| Stein: groß, mittel, klein | 20, 50, 100 |
| Eis, je Splitter | 50, 100 |
| Eisen | 150 |
| Ufo | 200 |
| Jäger | 300 |
| Je Schiff nach Eris | 1000 |

## 3 Asteroiden und Gegner

| Objekt | Verhalten |
|--------|-----------|
| ![](images/stone.png) Stein | Ein großer zerbricht in zwei mittlere, jeder davon in zwei kleine |
| ![](images/ice.png) Eis | Zersplittert beim ersten Treffer in vier schnelle Splitter |
| ![](images/iron.png) Eisen | Hält drei Treffer aus. Die ersten beiden schieben es an und hinterlassen Risse. Keine Bruchstücke |
| ![](images/saucer.png) Ufo | Überquert den Bildschirm und schießt |
| ![](images/hunter.png) Jäger | Fliegt ständig auf das Schiff zu und schießt |

Asteroiden können Ufos und Jägern nichts anhaben. Ihre Schüsse kann man nicht abschießen, nur ihnen ausweichen. Beide
kommen nie gleichzeitig, und man muss sie nicht abschießen, um eine Welle zu beenden.

## 4 Tipps

- Das Schiff wird von selbst langsamer. Wer schneller anhalten will, dreht es um und gibt Schub.
- Auch Schüsse und Asteroiden kommen auf der anderen Seite des Bildschirms zurück. Vor dem Flug über den Rand dorthin
  schauen.
- Eis aus der Entfernung beschießen, die Splitter sind schnell.
- Treffer schieben Eisen von einem weg. Es kommt auf der anderen Seite zurück, und zwar schneller.
- Ein Jäger ist langsamer als das Schiff und fliegt über das Ziel hinaus.
- Nicht stehen bleiben, solange ein neues Schiff blinkt: In dieser Zeit einen Jäger in der Nähe abschießen oder ihm
  davonfliegen.

## 5 Gamepad {.newpage}

Mit einem MEP-r4-Modul ab Softwareversion 7.1 lässt sich das Spiel mit einem Gamepad spielen, z. B.
mit einem PlayStation-DS4-Controller über Bluetooth. Wie man ihn koppelt, beschreibt das Handbuch des
MEP r4. Die Tasten des PC-1600 wirken weiterhin. Das Modul vor dem Start des Spiels einschalten, der Controller
kann später dazukommen.

Die Tasten heißen nach ihrer Lage, wie im Handbuch des MEP r4: Die South-Taste ist Kreuz beim DS4, A
beim Xbox-Controller und der Knopf eines Joysticks mit einem Knopf, die East-Taste ist Kreis oder B, die
TL- und TR-Taste sind die Schultertasten L1 und R1 oder LB und RB. Die Options-Taste heißt beim Xbox-Controller
Menü und im Handbuch des MEP r4 START. Richtungen gibt man mit dem Steuerkreuz oder dem linken Stick.

| Gamepad | Startbildschirm | Spiel | Nach einer Etappe, Spielende |
|---------|-----------------|-------|------------------------------|
| Links, rechts | Etappe wählen | Drehen | |
| Hoch | | Schub | |
| South-Taste, TR-Taste | Spiel starten | Schießen | Weiter |
| East-Taste, TL-Taste | Ende | Schub | Zurück zum Startbildschirm |
| Options-Taste | Ende | Aufgeben, zurück zum Startbildschirm | Zurück zum Startbildschirm |

Die Options-Taste wirkt immer wie BREAK. Im Titelbild und in der Pause führen East-, TL- und Options-Taste zurück, mit jeder
anderen Taste des Gamepads geht es weiter. Die Richtungen wirken dort nicht.

Pause und Ton gibt es nur auf den Tasten des PC-1600. Ein Joystick mit einem Knopf, z. B. der Atari CX40+ Wireless, reicht zum
Starten, Spielen und Fortsetzen: Hoch gibt Schub, der Knopf schießt.
