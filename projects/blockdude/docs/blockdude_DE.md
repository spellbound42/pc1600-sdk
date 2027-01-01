# SHARP PC-1600 "Block Dude" [(by spellbound)]{.by}

Puzzlespiel mit 15 Levels

![Das Spiel: Block Dude trägt einen Block](images/game.png)

Man führt Block Dude in jedem Level zur Tür. Er läuft, klettert Stufe für Stufe und trägt
Blöcke. Die Blöcke legt man so ab, dass sie Stufen bilden, und denkt voraus: Ein Block an der
falschen Stelle kann den Weg versperren. Dann gibt man auf und beginnt den Level neu.

Originalspiel von Brandon Sterner (Detached Solutions), nach Block-Man 1 von Soleau Software.

| | |
|---|---|
| Start | `BLOAD"__:BLOCKDUD.BIN"`, von jedem Gerät, auch `COM1:`. Das Spiel startet sofort |
| Erneuter Start | `CALL &C0C5` |
| Benötigt | nichts. Optional: Gamepad an einem MEP r4, siehe 4 |

> **WICHTIG**
>
> `BLOAD` und `CALL` können ein BASIC-Programm im Speicher überschreiben. Vorher sichern.

## 1 Regeln

- Block Dude läuft nach links und rechts. Eine Taste der anderen Richtung dreht ihn zuerst um.
- Er klettert auf eine Wand oder einen Block von einer Feldhöhe, wenn über ihm und darüber Platz
  ist.
- Er fällt, bis er auf etwas steht.
- SPACE vor einem Block hebt den Block auf, wenn über dem Block und über Block Dude Platz ist.
  Block Dude trägt ihn auf dem Kopf und geht nur dorthin, wo der Block Platz hat.
- SPACE mit Block legt den Block vor Block Dude ab; der Block fällt, bis er aufliegt. Vor dem Kopf
  muss Platz sein.
- Auf der Tür ist der Level geschafft.

## 2 Bildschirme und Tasten

::: {.shots}
![Levelauswahl: der Level als kleine Karte](images/select.png)

![Zoom-out: die ganze Breite des Levels](images/zoom.png)
:::

- **Titel:** Jede Taste führt zur Levelauswahl, nur BREAK beendet das Programm, zurück zu BASIC.
- **Levelauswahl:** der Level als kleine Karte, links seine Nummer. Nur freigeschaltete Levels sind wählbar.
- **Spiel:** Die Sicht folgt Block Dude nur so weit wie nötig. Eine mit 1, 3, 8 oder 2 eingestellte Sicht bleibt, solange er zu
  sehen ist.
- **Zoom-out:** die ganze Breite des Levels in kleinen Kacheln, die Tür blinkt.
- **Zwischen den Levels:** Der Bildschirm nennt den nächsten Level. Nach dem letzten Level führen ENTER und BREAK zur
  Levelauswahl.

| Taste | Levelauswahl | Spiel | Zoom-out | Zwischen den Levels |
|-------|--------------|-------|----------|---------------------|
| 4, 6, Links, Rechts | Vorheriger, nächster Level | Laufen oder umdrehen | | |
| 8, 2, Hoch, Runter | Karte scrollen | Eine Zeile nach oben, unten scrollen | 4 Zeilen scrollen | |
| 1, 3 | | 6 Spalten nach links, rechts scrollen (nur breite Level) | | |
| 5 | | Sicht auf Block Dude zentrieren | | |
| SPACE | | Block aufheben oder ablegen | | |
| MODE | | Zoom-out | Zurück zum Spiel | |
| ENTER | Level starten | | | Nächster Level |
| BREAK | Zurück zum Titel | Aufgeben, zurück zur Levelauswahl | Zurück zum Spiel | Zurück zur Levelauswahl |
| P | Passwort eingeben, siehe 3 | | | |

## 3 Fortschritt und Passwörter

Ein geschaffter Level schaltet den nächsten frei. Das Spiel merkt sich den höchsten
freigeschalteten Level, solange es im Speicher bleibt, auch nach BREAK, erneutem `CALL &C0C5`
oder dem Ausschalten. Ein neues `BLOAD` beginnt mit Level 1.

Wird ein Level zum ersten Mal freigeschaltet, zeigt der Bildschirm zwischen den Levels sein
Passwort. Man notiert es: Nach einem neuen `BLOAD` schaltet es den Level wieder frei.

P in der Levelauswahl öffnet die Passworteingabe in der unteren Zeile. Man gibt bis zu 5 Buchstaben ein, BS löscht einen, CL
alle. ENTER prüft: Ein gültiges Passwort schaltet seinen Level frei und wählt ihn, ein falsches zeigt `Invalid password`. BREAK
bricht ab.

## 4 Gamepad {.newpage}

Mit einem MEP-r4-Modul ab Softwareversion 7.1 lässt sich das Spiel mit einem Gamepad spielen, z. B.
mit einem PlayStation-DS4-Controller über Bluetooth. Wie man ihn koppelt, beschreibt das Handbuch des
MEP r4. Die Tasten des PC-1600 wirken weiterhin. Das Modul vor dem Start des Spiels einschalten, der Controller
kann später dazukommen.

Die Tasten heißen nach ihrer Lage, wie im Handbuch des MEP r4: Die South-Taste ist Kreuz beim DS4, A
beim Xbox-Controller und der Knopf eines Joysticks mit einem Knopf, die East-Taste ist Kreis oder B, die
TL- und TR-Taste sind die Schultertasten L1 und R1 oder LB und RB, die North-Taste ist Dreieck oder Y.
Die Options-Taste heißt beim Xbox-Controller Menü und im Handbuch des MEP r4 START. Richtungen gibt man
mit dem Steuerkreuz oder dem linken Stick.

| Gamepad | Levelauswahl | Spiel | Zoom-out | Zwischen den Levels |
|---------|--------------|-------|----------|---------------------|
| Links, rechts | Vorheriger, nächster Level | Laufen oder umdrehen | | |
| Hoch, runter | Karte scrollen | Eine Zeile nach oben, unten scrollen | 4 Zeilen scrollen | |
| South-Taste, TR-Taste | Level starten | Block aufheben oder ablegen | | Nächster Level |
| East-Taste, TL-Taste | Zurück zum Titel | Zoom-out | Zurück zum Spiel | Zurück zur Levelauswahl |
| North-Taste | | Sicht auf Block Dude zentrieren | | |
| Options-Taste | Zurück zum Titel | Aufgeben, zurück zur Levelauswahl | Zurück zum Spiel | Zurück zur Levelauswahl |

Die Options-Taste wirkt immer wie BREAK. Auf dem Titel beenden East-, TL- und Options-Taste das Programm, jede andere Taste
des Gamepads führt zur Levelauswahl. Die Richtungen wirken dort nicht.

Im Spiel wiederholt sich eine gehaltene Richtung, Block Dude läuft also weiter. Eine gehaltene Taste des
PC-1600 wiederholt sich nicht.

Das Scrollen nach links und rechts und die Passwörter gibt es nur auf den Tasten des PC-1600. Ein Joystick mit einem Knopf,
z. B. der Atari CX40+ Wireless, reicht zum Lösen der Levels und zum Fortsetzen.
