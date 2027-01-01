# SHARP PC-1600 "Solo Pool" [(by spellbound)]{.by}

Poolbillard für eine Person

::: {.shots}
![Das Titelbild](images/title.png)

![Ein neuer Tisch](images/table.png)
:::

Alle fünf Kugeln sollen mit möglichst wenigen Stößen in die Löcher. Zielen, Stärke wählen, stoßen und zusehen, wohin die
Kugeln rollen. Man spielt gegen den eigenen Bestwert.

| | |
|---|---|
| Start | `BLOAD"__:POOL.BIN"`, von jedem Gerät, auch `COM1:`. Das Spiel startet sofort |
| Erneuter Start | `CALL &C0C5` |
| Benötigt | nichts. Optional: Gamepad an einem MEP r4, siehe 4 |

> **WICHTIG**
>
> `BLOAD` und `CALL` können ein BASIC-Programm im Speicher überschreiben. Vorher sichern.

## 1 Bildschirm und Tasten

::: {.shots}
![Noch drei Kugeln, die Linie zeigt die Richtung](images/aim.png)

![Der Tisch ist leer, mit neuem Bestwert](images/record.png)
:::

Rechts stehen die Stöße dieses Spiels (`Shot`), der Bestwert (`Best`) und als senkrechter Balken die Stärke des nächsten
Stoßes.

| Taste | Spiel | Nach dem Ende eines Spiels |
|-------|-------|----------------------------|
| 4, 6 | Zielen: die gepunktete Linie nach links, rechts drehen. Antippen dreht ein wenig, gedrückt halten dreht schnell | |
| 8, 2 | Mehr, weniger Stärke, in 8 Stufen | |
| SPACE | Stoßen | |
| ENTER | | Neuer Tisch |
| BREAK | Neuer Tisch. Auf einem neuen Tisch, vor dem ersten Stoß: Ende, zurück zu BASIC | Ende, zurück zu BASIC |
| S | Ton aus, ein | Ton aus, ein |

Vom Titelbild führt jede Taste zum Tisch, nur BREAK beendet dort das Programm. Das Ende eines Spiels ist erreicht, wenn die
Musik vorbei ist.

Der nächste Stoß ist möglich, sobald alle Kugeln ruhen.

Nach `BEEP OFF` in BASIC startet das Spiel ohne Ton, S schaltet ihn ein.

## 2 Regeln {.newpage}

- Gestoßen wird die weiße Kugel. Die fünf schwarzen müssen in die sechs Löcher: in den Ecken und in der Mitte der langen
  Seiten.
- Jeder Stoß zählt eins. Es ist gleich, welche Kugel man trifft und ob man überhaupt eine trifft.
- Fällt die weiße Kugel in ein Loch, kostet das einen weiteren Stoß. Sie kommt links wieder auf den Tisch.
- Ist die letzte schwarze Kugel im Loch, ist das Spiel zu Ende. Mit weniger Stößen als je zuvor ist ein Rekord aufgestellt.

Das Spiel merkt sich den Bestwert, solange es im Speicher bleibt, auch nach BREAK, erneutem `CALL &C0C5` oder dem
Ausschalten. Ein neues `BLOAD` beginnt ohne Bestwert.

## 3 Tipps

- Die Linie zeigt den Weg der Mitte der weißen Kugel. Eine getroffene Kugel rollt von der Stelle weg, an der die weiße sie
  berührt: Trifft man sie rechts, rollt sie nach links.
- Stärke 1 rollt eine halbe Tischlänge weit, jede weitere Stufe etwa eine halbe Länge mehr.
- Erst mit gedrückter Taste schnell drehen, dann durch Antippen genau zielen. Auf große Entfernung entscheidet ein einziges
  Antippen.
- Nicht immer fest stoßen: Bei einem sanften Stoß weiß man, wo die weiße Kugel liegen bleibt, und dort beginnt der nächste.
- Von der Bande kommen die Kugeln in etwas flacherem Winkel zurück.
- Gerade getroffen übernimmt eine schwarze Kugel das ganze Tempo, und die weiße bleibt sofort stehen. So folgt sie ihr nicht
  ins Loch. Seitlich getroffen rollen beide weiter.

## 4 Gamepad

Mit einem MEP-r4-Modul ab Softwareversion 7.1 lässt sich das Spiel mit einem Gamepad spielen, z. B.
mit einem PlayStation-DS4-Controller über Bluetooth. Wie man ihn koppelt, beschreibt das Handbuch des
MEP r4. Die Tasten des PC-1600 wirken weiterhin. Das Modul vor dem Start des Spiels einschalten, der Controller
kann später dazukommen.

Die Tasten heißen nach ihrer Lage, wie im Handbuch des MEP r4: Die South-Taste ist Kreuz beim DS4, A
beim Xbox-Controller und der Knopf eines Joysticks mit einem Knopf, die East-Taste ist Kreis oder B, die
TL- und TR-Taste sind die Schultertasten L1 und R1 oder LB und RB. Die Options-Taste heißt beim Xbox-Controller
Menü und im Handbuch des MEP r4 START. Richtungen gibt man mit dem Steuerkreuz oder dem linken Stick.

| Gamepad | Spiel | Nach dem Ende eines Spiels |
|---------|-------|----------------------------|
| Links, rechts | Zielen | |
| Hoch, runter | Mehr, weniger Stärke | |
| South-Taste, TR-Taste | Stoßen | Neuer Tisch |
| East-Taste, TL-Taste | | Ende |
| Options-Taste | Neuer Tisch. Auf einem neuen Tisch, vor dem ersten Stoß: Ende | Ende |

Die Options-Taste wirkt immer wie BREAK. Im Titelbild beenden East-, TL- und Options-Taste das Programm, jede andere Taste des
Gamepads führt zum Tisch. Die Richtungen wirken dort nicht.

Den Ton schaltet man nur auf den Tasten des PC-1600. Ein Joystick mit einem Knopf, z. B. der Atari CX40+ Wireless, reicht zum
Spielen und Fortsetzen.
