# SHARP PC-1600 "Block Dude" [(by spellbound)]{.by}

Puzzlespiel mit 11 Levels

![Das Spiel: Block Dude trägt einen Block](images/game.png)

Man führt Block Dude in jedem Level zur Tür. Er läuft, klettert Stufe für Stufe und trägt
Blöcke. Die Blöcke legt man so ab, dass sie Stufen bilden, und denkt voraus: Ein Block an der
falschen Stelle kann den Weg versperren. Dann gibt man auf und beginnt den Level neu.

Originalspiel von Brandon Sterner (Detached Solutions), nach Block-Man 1 von Soleau Software. Die
Level-Layouts fallen nicht unter die MIT-Lizenz dieses Programms.

| | |
|---|---|
| Start | `BLOAD"__:BLOCKDUD.BIN"`, von jedem Gerät, auch `COM1:`. Das Spiel startet sofort |
| Erneuter Start | `CALL &C0C5` |
| Benötigt | nichts |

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

### Titel

| Taste | Funktion |
|-------|----------|
| beliebige Taste | Zur Levelauswahl |
| BREAK | Ende, zurück zu BASIC |

### Levelauswahl

Der Level als kleine Karte, links seine Nummer. Nur freigeschaltete Levels sind wählbar.

| Taste | Funktion |
|-------|----------|
| 4, 6, Links, Rechts | Vorheriger, nächster Level |
| 8, 2, Hoch, Runter | Karte scrollen |
| SPACE, ENTER | Level starten |
| P | Passwort eingeben, siehe 3 |
| BREAK | Zurück zum Titel |

### Spiel

| Taste | Funktion |
|-------|----------|
| 4, 6, Links, Rechts | Laufen oder umdrehen |
| SPACE | Block aufheben oder ablegen |
| 1, 3 | 6 Spalten nach links, rechts scrollen |
| 8, 2, Hoch, Runter | Eine Zeile nach oben, unten scrollen |
| 5 | Sicht auf Block Dude zentrieren |
| MODE | Zoom-out |
| BREAK | Aufgeben, zurück zum Titel |

Die Sicht folgt Block Dude nur so weit wie nötig. Eine mit 1, 3, 8 oder 2 eingestellte Sicht
bleibt, solange er zu sehen ist.

### Zoom-out

Die ganze Breite des Levels in kleinen Kacheln, die Tür blinkt.

| Taste | Funktion |
|-------|----------|
| 8, 2, Hoch, Runter | 4 Zeilen scrollen |
| MODE, BREAK | Zurück zum Spiel |

## 3 Fortschritt und Passwörter

Ein geschaffter Level schaltet den nächsten frei. Das Spiel merkt sich den höchsten
freigeschalteten Level, solange es im Speicher bleibt, auch nach BREAK, erneutem `CALL &C0C5`
oder dem Ausschalten. Ein neues `BLOAD` beginnt mit Level 1.

Wird ein Level zum ersten Mal freigeschaltet, zeigt der Bildschirm zwischen den Levels sein
Passwort. Man notiert es: Nach einem neuen `BLOAD` schaltet es den Level wieder frei.

| Taste | Funktion |
|-------|----------|
| P | Levelauswahl: Passworteingabe in der unteren Zeile |
| A–Z | Buchstabe, bis zu 5 |
| BS, CL | Einen Buchstaben löschen, alle löschen |
| ENTER | Prüfen: Ein gültiges Passwort schaltet seinen Level frei und wählt ihn, ein falsches zeigt `Invalid password` |
| BREAK | Abbrechen |
