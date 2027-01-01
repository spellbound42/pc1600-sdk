# SHARP PC-1600 "Moon Rover" [(by spellbound)]{.by}

Side-Scroller mit 16 Levels

::: {.shots}
![Das Titelbild](images/title.png)

![Sprung über einen Krater, voraus Fels und Ufo](images/game.png)
:::

Man fährt den Rover von Mondstation zu Mondstation, springt über Krater und Felsen, schießt Felsen
klein und behält den Himmel im Auge: Dort kommen Drifter und werfen Bomben ab. Der Boden steht nie
still, und jeder Level endet mit seiner schwersten Stelle.

| | |
|---|---|
| Start | `BLOAD"__:MOON.BIN"`, von jedem Gerät, auch `COM1:`. Das Spiel startet sofort |
| Erneuter Start | `CALL &80C5` |
| Benötigt | RAM-Modul mit mindestens 16 KB in S1. Optional: Gamepad an einem MEP r4, siehe 5 |

> **WICHTIG**
>
> `BLOAD` und `CALL` können ein BASIC-Programm im Speicher überschreiben. Vorher sichern.

## 1 Bildschirme und Tasten

::: {.shots}
![Startbildschirm: Level und Checkpoint](images/select.png)

![In der Station: Punkte, Rover, nächster Level](images/station.png)
:::

| Taste | Startbildschirm | Spiel | In der Station, Spielende |
|-------|-----------------|-------|---------------------------|
| 4, 6 | Unter den erreichten Checkpoints wählen | Bremsen, Gas geben: Der Rover fällt zurück, fährt voraus | |
| Links, Rechts | Wie 4, 6 | | |
| 8 | | Springen | |
| SPACE | | Gleichzeitig nach vorn und oben schießen, gedrückt halten für Dauerfeuer | |
| ENTER | Spiel starten | | Weiter |
| BREAK | Ende, zurück zu BASIC | Aufgeben, zurück zum Startbildschirm | Zurück zum Startbildschirm |
| P | | Pause | |
| S | Ton aus, ein | Ton aus, ein | |

In der Luft geben 4 und 6 Schub nach hinten und nach vorn. Mit 6 wird der Sprung weiter. In einer Station fährt der Rover von
selbst, die Tasten wirken dort nicht.

Aus dem Titelbild und aus einer Pause geht es mit jeder Taste weiter. Nur BREAK führt zurück: aus dem Titelbild zu BASIC, aus
der Pause zum Startbildschirm.

Nach einer Fahrt, am Ende eines Spiels und in der Pause reagiert das Spiel in der ersten Sekunde auf keine Taste. So
überspringt Dauerfeuer den Bildschirm nicht.

Nach `BEEP OFF` in BASIC startet das Spiel ohne Ton, S schaltet ihn ein.

## 2 Regeln {.newpage}

- Ein Spiel beginnt mit 3 Rovern und 0 Punkten. Oben links stehen die Reserve-Rover, oben rechts die
  Punkte.
- Ein Krater, ein Fels oder eine Bombe kostet einen Rover. Die Fahrt geht an derselben Stelle weiter.
  Nach dem letzten Rover ist das Spiel zu Ende.
- Ab Level 5 bringt jeder Level ohne Crash einen weiteren Rover, bis höchstens 5.
- Nach Level 4, 8 und 12 ist die Station ein **Checkpoint**. Er füllt auf 3 Rover auf, und ab dann kann
  ein Spiel dort beginnen.
- Der Bildschirm in der Station zeigt neue Rover getrennt an: `2+1`.

Das Spiel merkt sich die Checkpoints, solange es im Speicher bleibt, auch nach BREAK, erneutem
`CALL &80C5` oder dem Ausschalten. Ein neues `BLOAD` beginnt mit Level 1.

| Ereignis | Punkte |
|----------|--------|
| Drifter abgeschossen | 100 |
| Krater oder Fels übersprungen | 50 |
| Fels weggeschossen | 20 |
| Level ohne Crash | 500 |
| Je Rover nach Level 16 | 1000 |

## 3 Hindernisse und Drifter

- **Krater:** überspringen. Die breitesten brauchen Schub.
- **Fels:** überspringen oder wegschießen, jeder Schuss trägt ein Stück ab. Manche sind zu breit für
  einen Sprung: erst schießen.
- **Harter Kern:** das gemusterte Ende mancher Felsen. Schüsse tragen es nicht ab, man muss darüber
  springen.

| Drifter | Verhalten |
|---------|-----------|
| ![](images/saucer.png) Ufo | Wirft eine Bombe von vorn ab. Bremsen, oder über die Bombe springen, wenn hinten kein Platz ist |
| ![](images/crab.png) Krabbe | Kommt von hinten und wirft zwei Bomben ab. Beiden davonfahren, oder bremsen und unter sie gelangen |
| ![](images/hunter.png) Jäger | Wie das Ufo, aber doppelt so schnell |
| ![](images/miner.png) Minenleger | Seine Mine sprengt vor dem Rover einen Krater in den Boden |

Auch Bomben lassen sich abschießen. Schüsse gehen senkrecht nach oben, treffen also nur, was über dem
Rover ist.

## 4 Tipps

- Der Boden bewegt sich immer gleich schnell. Weiter rechts heißt nicht schneller: Nur ein Rover, der
  sich auf dem Bildschirm nach vorn bewegt, springt weiter.
- Breiter Krater: in der linken Hälfte des Fahrbereichs bleiben, springen und in der Luft 6 drücken. Am
  rechten Rand wirkt der Schub nicht.
- Vor einem weiten Sprung nicht bremsen. Der Schub müsste das erst ausgleichen.
- Hinter dem Rover etwas Platz zum Bremsen lassen, wenn ein Drifter kommt.

## 5 Gamepad {.newpage}

Mit einem MEP-r4-Modul ab Softwareversion 7.1 lässt sich das Spiel mit einem Gamepad spielen, z. B.
mit einem PlayStation-DS4-Controller über Bluetooth. Wie man ihn koppelt, beschreibt das Handbuch des
MEP r4. Die Tasten des PC-1600 wirken weiterhin. Das Modul vor dem Start des Spiels einschalten, der Controller
kann später dazukommen.

Die Tasten heißen nach ihrer Lage, wie im Handbuch des MEP r4: Die South-Taste ist Kreuz beim DS4, A
beim Xbox-Controller und der Knopf eines Joysticks mit einem Knopf, die East-Taste ist Kreis oder B, die
TL- und TR-Taste sind die Schultertasten L1 und R1 oder LB und RB. Die Options-Taste heißt beim Xbox-Controller
Menü und im Handbuch des MEP r4 START. Richtungen gibt man mit dem Steuerkreuz oder dem linken Stick.

| Gamepad | Startbildschirm | Spiel | In der Station, Spielende |
|---------|-----------------|-------|---------------------------|
| Links, rechts | Checkpoint wählen | Bremsen, Gas geben | |
| Hoch | | Springen | |
| South-Taste, TR-Taste | Spiel starten | Schießen | Weiter |
| East-Taste, TL-Taste | Ende | Springen | Zurück zum Startbildschirm |
| Options-Taste | Ende | Aufgeben, zurück zum Startbildschirm | Zurück zum Startbildschirm |

Die Options-Taste wirkt immer wie BREAK. Im Titelbild und in der Pause führen East-, TL- und Options-Taste zurück, mit jeder
anderen Taste des Gamepads geht es weiter. Die Richtungen wirken dort nicht.

Pause und Ton gibt es nur auf den Tasten des PC-1600. Ein Joystick mit einem Knopf, z. B. der Atari CX40+ Wireless, reicht zum
Starten, Spielen und Fortsetzen: Hoch springt, der Knopf schießt.
