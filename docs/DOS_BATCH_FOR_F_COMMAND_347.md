# Stage 347 – Befehlsausgabe mit FOR /F auswerten

In einer Batch-Datei führt dieses Beispiel \`DIR\` einmal aus und gibt
jede Zeile der erfassten Ausgabe aus.

~~~bat
FOR /F "delims=" %%A IN ('DIR') DO ECHO %%A
~~~

Direkt am DOS-Prompt wird die Variable mit einem Prozentzeichen geschrieben.

~~~bat
FOR /F "delims=" %A IN ('DIR') DO ECHO %A
~~~

\`skip=\`, \`eol=\`, \`tokens=\` und \`delims=\` werden auf die erfasste Ausgabe
angewandt. In einfachen Anführungszeichen sind auch die bereits
unterstützten Befehlsfolgen mit \`&&\` und Pipes mit \`|\` möglich.

~~~bat
FOR /F "tokens=1,2 delims=," %%A IN ('ECHO links,rechts | CAT') DO ECHO %%A %%B
~~~

Mit \`USEBACKQ\` stehen Befehle zwischen Backticks. Die Dateiquelle in
\`IN (...)\` ist weiterhin verfügbar.

Die Befehle laufen in der aktuellen DOS-Sitzung. Änderungen mit \`SET\`
oder \`CD\` wirken daher in dieser Sitzung. Für interaktive Befehle wie
\`PAUSE\` und \`FORMAT\` ist der direkte Aufruf am Prompt vorgesehen.
Die Erfassung umfasst bis zu 512 KiB. Pipes innerhalb des Befehls
verwenden das vorhandene Limit von 8 KiB. Die Auswertung verarbeitet
Zeilen bis 511 Bytes und zählt sie zum gemeinsamen Ablaufbudget von
1024 Schritten.
