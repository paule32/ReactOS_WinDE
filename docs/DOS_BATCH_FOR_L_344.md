# Stage 344 – Numerische Schleifen mit FOR /L

In einer Batch-Datei gibt diese Schleife die Zahlen 1 bis 10 aus.

```bat
FOR /L %%i IN (1,1,10) DO ECHO %%i
```

Die drei Werte stehen für Startwert, Schrittweite und Endwert. Sie können
auch aus Batch-Parametern oder Umgebungsvariablen stammen. Der Endwert
wird ausgegeben, wenn die Schrittfolge ihn erreicht.

Am DOS-Prompt wird die Schleifenvariable mit einem Prozentzeichen
geschrieben. Eine negative Schrittweite zählt abwärts.

```bat
FOR /L %i IN (10,-2,2) DO ECHO %i
```

Eine positive Schrittweite mit Startwert oberhalb des Endwerts ergibt
null Durchläufe. Bei negativer Schrittweite gilt das entsprechend für
einen Startwert unterhalb des Endwerts. Erlaubt sind vorzeichenbehaftete
32-Bit-Dezimalzahlen. Eine Schrittweite von null, fehlende Werte und
Zahlen außerhalb dieses Bereichs führen zu einer Fehlermeldung
(`ERRORLEVEL=1`).

`FOR /L` verwendet dieselbe Laufzeitgrenze wie `FOR`. Am Prompt sind es
1024 Schleifendurchläufe pro Eingabe. In einer Batch-Datei zählen
Schleifendurchläufe und Batch-Zeilen zum gemeinsamen Limit von 1024.
