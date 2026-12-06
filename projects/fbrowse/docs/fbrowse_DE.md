# SHARP PC-1600 Dateibrowser "FB" [(by spellbound)]{.by}

Zwei-Fenster-Dateimanager für S2, S3 und X

![FB: links S2, rechts S3, DATA.BIN markiert](images/split.png)

FB zeigt zwei Geräte nebeneinander. Man sieht, was darauf liegt, markiert Dateien und kopiert,
löscht oder benennt sie um. FB lädt auch BASIC-Programme und Binärdateien.

| | `FB.BIN` | `FBD.BIN` |
|---|---|---|
| Benötigt | nichts | ein RAM-Modul mit mindestens 16 KB in S1 als Erweiterungsspeicher (S0) |
| Start | `BLOAD"__:FB.BIN"` | `BLOAD"__:FBD.BIN"` |
| Erneuter Start | `CALL &C0C5` | `CALL &80C5` |
| Unterverzeichnisse auf S3 | nein | ja |
| Sortierte Listen | nein | ja |
| Filter | nein | ja |
| Dateien pro Fenster | 64, mit CE-1600F 32 | 128 |

Unterstützte Geräte: `S2:` (RAM-Disk oder ROM-Modul), `S3:` (MEP-Modul) und `X:` (CE-1600F).

> **WICHTIG**
>
> - `BLOAD` und `CALL` können ein BASIC-Programm im Speicher überschreiben. Vorher sichern.
> - Die beiden Fenster zeigen nie dasselbe Gerät.

## 1 Der Bildschirm

| Zeile | Inhalt |
|-------|--------|
| Kopfzeile | Gerät und Anzahl der Dateien je Fenster |
| Liste | Dateinamen. Der Cursor steht im aktiven Fenster, markierte Dateien sind invertiert |
| Menüzeile | Die Bedeutung der Funktionstasten F1–F6 |

UP/DN blendet die Kopfzeile aus oder ein, RCL die Menüzeile. Jede ausgeblendete Zeile gibt der Liste
eine Zeile mehr. Die Funktionstasten wirken auch bei ausgeblendeter Menüzeile, wie die RESERVE-Tasten des PC-1600.

MODE schaltet auf die Zoom-Ansicht: das aktive Fenster über die volle Breite, mit der Größe jeder
Datei und `P` für eine geschützte Datei. Die Kopfzeile zeigt den freien Platz, bei `FBD.BIN` auf S3
den Pfad.

::: {.shots}
![Zoom-Ansicht von S3 in FBD.BIN: Pfad, Verzeichnisse und Dateigrößen](images/zoom.png)

![Kopf- und Menüzeile ausgeblendet: vier Listenzeilen](images/hidden.png)
:::

## 2 Was möchten Sie tun?

| Aufgabe | So geht es |
|---------|------------|
| In der Liste bewegen | Auf, ab |
| Zu einem Namen springen | Ein Buchstabe oder eine Ziffer: Der Cursor springt zum nächsten Eintrag, der damit beginnt. Erneutes Drücken springt zum nächsten Treffer, nach dem letzten wieder zum ersten. Kein Treffer: ein Piepton |
| Fenster wechseln | Links, rechts (geteilte Ansicht) |
| Gerät wählen | F4 `DEV`: S2, S3, X oder keines, der Reihe nach. Nur vorhandene Geräte, nicht das des anderen Fensters |
| Dateien markieren | SPACE markiert die Datei unter dem Cursor oder hebt die Markierung auf und geht eine Zeile weiter. F5 `ALL` markiert alle Dateien oder hebt alle Markierungen auf, wenn alle markiert sind |
| Kopieren | F1 `CPY` kopiert die markierten Dateien oder die Datei unter dem Cursor auf das Gerät des anderen Fensters. BREAK bricht einen laufenden Kopiervorgang ab |
| Löschen | F2 `DEL`: die markierten Dateien oder die Datei unter dem Cursor |
| Umbenennen | F3 `REN`: den neuen Namen für die Datei unter dem Cursor eingeben |
| Programm laden | ENTER auf einer `.BAS`- oder `.BIN`-Datei. FB fragt mit dem Befehl, z. B. `LOAD"S3:HELLO.BAS"?`. YES beendet FB, und BASIC lädt die Datei |
| Verzeichnis wechseln (`FBD.BIN`) | ENTER oder `+` auf einem Unterverzeichnis wechselt hinein. `-` geht eine Ebene nach oben, `/` ins Root |
| Liste neu einlesen, z. B. nach einem Wechsel des Sticks oder der Diskette | `*` auf S3 oder X. Die Markierungen gehen verloren |
| Liste filtern (`FBD.BIN`) | F6 `FLT`: eine Maske mit Platzhaltern eingeben (z. B. `*.BAS`, `GAME?.*`, `TEST*`). `?` steht für ein Zeichen, `*` für den Rest des Namens oder der Erweiterung (`?` ist SHIFT `/`). Eine leere Maske beendet den Filter. Unterverzeichnisse werden immer angezeigt. Die Kopfzeile zeigt `*` zwischen Anzahl und `Files`, z. B. `S3:  2*Files`, die Zoom-Ansicht die Maske. F4 `DEV` beendet den Filter |
| Größen und freien Platz ansehen | MODE |
| Beenden | BREAK |

::: {.shots}
![Zwei markierte Dateien kopieren](images/copy.png)

![Ein Programm laden](images/load.png)
:::

`FBD.BIN` listet zuerst die Unterverzeichnisse von S3, mit `/` statt des Punkts, z. B.: `TOPGAMES/`. Sie lassen sich nicht markieren, kopieren, löschen oder umbenennen. Das zuletzt
angezeigte Verzeichnis bleibt nach dem Ende das aktuelle.

::: {.shots}
![Filter `*.BAS` auf S3 in der geteilten Ansicht](images/filter-split.png)

![Filter `*.B*` auf S2 in der Zoom-Ansicht](images/filter.png)
:::

## 3 Tasten

| Taste | Funktion |
|-------|----------|
| Auf, ab | Cursor bewegen, Liste blättern |
| Links, rechts | Fenster wechseln (geteilte Ansicht) |
| SPACE | Datei markieren oder Markierung aufheben, dann eine Zeile weiter |
| MODE | Zwischen geteilter Ansicht und Zoom-Ansicht wechseln |
| ENTER | `.BAS`- oder `.BIN`-Datei laden. `FBD.BIN`: in ein Unterverzeichnis wechseln |
| F1–F6 | Wie in der Menüzeile angezeigt, siehe unten |
| UP/DN | Kopfzeile aus- oder einblenden |
| RCL | Menüzeile aus- oder einblenden |
| `+` | `FBD.BIN`, S3: in das Unterverzeichnis unter dem Cursor wechseln |
| `-` | `FBD.BIN`, S3: eine Ebene nach oben |
| `/` | `FBD.BIN`, S3: ins Root |
| `*` | S3, X: Liste neu einlesen. Bei `FBD.BIN` auf S3: das Root, wenn das Verzeichnis weg ist |
| A–Z, 0–9 | Cursor zum nächsten Eintrag, der mit dem Zeichen beginnt |
| BREAK | FB beenden. Während eines Kopiervorgangs: Kopieren abbrechen |
| BS, CL | Namenseingabe, Filter: ein Zeichen löschen, das Feld leeren |

Alle Tasten außer MODE, UP/DN und RCL wirken auf das aktive Fenster.

## 4 Menüs

| Situation | F1 | F2 | F3 | F4 | F5 | F6 |
|-----------|----|----|----|----|----|----|
| Liste | `CPY` | `DEL` | `REN` | `DEV` | `ALL` | `FLT` (`FBD.BIN`) |
| Frage: kopieren, löschen, laden | `YES` | | | | | `ESC` |
| Zieldatei existiert: `Replace NAME.EXT?` | `YES` | `NO` | `ALL` | | | `ESC` |
| Namenseingabe (umbenennen, filtern) | | | | | | `ESC` |
| Meldung | `OK` | | | | | |

`NO` überspringt diese Datei, `ALL` ersetzt sie und alle weiteren Dateien ohne Rückfrage, `ESC`
bricht das Kopieren ab. Die Namenseingabe übernimmt den neuen Namen mit ENTER.

## 5 Meldungen {.newpage}

Eine Meldung nennt die Datei und den Grund, z. B. `GAME.BAS: protected`.

| Text | Bedeutung |
|------|-----------|
| `protected` | Die Datei ist geschützt und lässt sich nicht löschen |
| `exists` | Eine Datei mit dem neuen Namen gibt es schon |
| `invalid name` | Der Name ist kein gültiger 8.3-Name oder enthält `?` oder `*` |
| `not found` | Die Datei ist nicht mehr da |
| `device full` | Auf dem Zielgerät ist kein Platz mehr |
| `no target device` | Das andere Fenster zeigt kein Gerät |
| `no directory` | `FBD.BIN`: Das Unterverzeichnis ist nicht mehr da |
| `no device`, `no media` | Das Gerät fehlt oder hat keine Diskette bzw. keinen Stick |
| `unsupported` | Das Gerät unterstützt die Funktion nicht |
| `access error`, `error` | Ein anderer Fehler des Geräts |

In der Liste und der Kopfzeile:

| Text | Bedeutung |
|------|-----------|
| `<no files>` | Das Gerät hat keine Dateien |
| `<F4: DEV>` | Das Fenster zeigt kein Gerät, F4 wählt eines |
| `<truncated>` | Mehr Dateien, als in die Liste passen |
| `<DIR>` | Zoom-Ansicht: ein Unterverzeichnis |
| `n/a` | Zoom-Ansicht: Das Gerät kann den freien Platz nicht angeben (MEP) |
| `<no device>` | Kopfzeile: Das Fenster zeigt kein Gerät |
| `absent`, `no media`, `error` | Kopfzeile: Zustand des Geräts |
