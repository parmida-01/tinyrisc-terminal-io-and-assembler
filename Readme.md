# Beschreibung der Aufgabe:
Ziel des Projekts war die Erweiterung der TinyRISC-CPU um grundlegende Peripherieunterstützung zur Textausgabe über ein simuliertes Terminal. Dafür wurde ein Memory-Mapped TERMINAL-Modul entwickelt, das Eingaben an eine fest definierte Adresse als Zeichen interpretiert und ausgibt. 
Zur vereinfachten Nutzung dieses Features sollten zusätzlich Standardbibliotheken in TinyRISC-Assembler mit einer print-Funktion (und weiteren Funktionen), sowie eine minimalistische Calling Convention eingeführt. Diese erlauben es, Funktionen mit Parametern einheitlich aufzurufen und korrekt zurückzukehren. 
Darüber hinaus musste der vorhandene TinyAssembler erweitert werden, um:
- die Anweisung jal zu unterstützen
- Labels zu verarbeiten
- einen einfachen Linking-Mechanismus bereitzustellen, mit dem externe Libraries eingebunden werden können
Zum Testen und zur Verwendung des Terminals sollten CLI-Optionen wie --terminal-file und --latency pber ein C/C++-Rahmenprogramm konfigurierbar sein.

# Aufgabenbereiche: 
#### Tabitha: 

>Terminal Modul, Erweiterung der CPU um das Modul, Libraries 

Für das Projekt wurde das Terminal-Modul als Memory-Mapped I/O-Komponente implementiert, welches Schreibzugriffe auf die Adresse 0xFFFFFFFF abfängt und zur Zeichenausgabe nutzt. Gemäß der Aufgabenbeschreibung werden nur die niederwertigen 8 Bit der Daten (wdata) im Little-Endian-Format verarbeitet. Das Modul unterstützt zwei Ausgabemodi: Direkte Ausgabe auf std::cout oder Zwischenspeicherung in einem Buffer für Dateiausgabe, was über den Parameter terminalToStdout konfigurierbar ist. 
Die Latenzsteuerung wurde strikt umgesetzt, sodass bei jedem Schreibzugriff das ready-Signal für die angegebene Anzahl von Takten(--latency) auf 0 gesetzt wird, um die Synchronisation mit dem Terminal zu gewährleisten. Bei Empfang eines Null-Terminators wird das end-Singal für einen Talt aktiviert und std::cout geflusht.

#### Parmida:

> Erweiterung des Assemblers zur Erkennung von Labels und Implementierung der jal-Instruktion im Assembler und der CPU.
- Im Assembler wird das gesamte Programm in einem ersten Durchlauf analysiert, um alle Labels zu finden. Die Adressen der Labels werden in einem Array gespeichert, sodass sie bei der Übersetzung der Instrultionen im zweiten Durchlauf direkt aufgelöst werden können. 
- Für die jal-Instruktion im Assembler wird die Zieladresse durch den Offset in den Maschinencode übersetzt und entsprechend im Instruktionsformat abgeleget. 
- In der CPU wurde die Ausführung der jal-Instruktion implementiert, indem der aktuelle Wert von PC + 4 über die ALU berechnet und in das Register 3 geschrieben wird. Danach wird der PC auf die Zieladresse des Sprungs gesetzt.

#### Agata: 
>Linking Libraries, Rahmenprogramm, run_simulation, Result

Beim Parsen der Kommandozeile werden zusätzliche Library-Files erkannt und validiert. Nach dem Laden der Hauptdatei in einen char*-Buffer wird eine ebreak-Instruction angehängt. Für jede Library wird der Buffer erweitert und deren Inhalt angehängt, sodass ein zusammenhängender char*-Assembly-Code (Main + Libraries) entsteht, der anschließend weiterverarbeitet wird.
Das Rahmenprogramm parst Kommandozeilen-Flags, validiert Dateien und setzt Simulationsparameter. Es lädt binäre Instruktionen, wandelt sie in einen uint32_t-Buffer um und übergibt diesen an run_simulation.cpp.
run_simulation lädt die Instruktionen in eine Map, initialisiert das RISC-Modul mit konfigurierbarer Latenz und startet die Simulation.
Nach Abschluss der Simulation werden Zykluszahl, Output-Vector und Outs aus dem RISC-Modul ausgelesen. Der Output-Vector wird bei Bedarf in einen char*-String konvertiert und im Ergebnis-Struct an project.c zurückgegeben. Terminal-Output wird in eine Datei geschrieben, weitere Resultate auf der Konsole ausgegeben.

# Literaturrecherche:
### Memory Mapping:
Memory Mapping bedeutet, dass es keine speziellen Ein- und Ausgabebefehle gibt. Stattdessen nutzt die CPU normale Speicherbefehle (z.B. LOAD und STORE), um mit I/O-Geräten zu kommunizieren. 
Jedes I/O-Gerät bekommt dafür eine feste Adresse im regulären Speicherbereich zugewiesen. Wenn die CPU auf solche Adressen zugreift, liest oder schreibt sie damit effektiv auf das jeweilige Gerät. (https://www.geeksforgeeks.org/computer-organization-architecture/memory-mapped-i-o-and-isolated-i-o/?)
Eine Alternative zu Memory-Mapped-I/O-Systemen (MMIO) ist Port-Mapped I/O (PMIO), bei der I/O-Geräte über einen eigenen Adressraum und spezielle Befehle (IN, OUT) angesprochen werden. Diese Methode trennt Speicher- und I/O-Zugriffe strikt, ist aber weniger flexibel und heute seltener in modernen Architekturen. (https://www.bogotobogo.com/Embedded/memory_mapped_io_vs_port_mapped_isolated_io.php)

### Linking: 
Linking bezeichnet den Prozess, bei dem verschiedene Code-Module zu einem vollständigen ausführbaren Programm zusammengefügt werden, indem symbolische Verweise aufgelöst und die benötigten Programmbestandteile an die richtigen Stellen eingefügt oder referenziert werden.
https://people.cs.pitt.edu/~xianeizhang/notes/Linking.html 23.07.2025 21:30

Unterschied zwischen einfachem Linking im TinyAssembler und herkömmlichen Linkern
Unser TinyAssembler nutzt eine vereinfachte Form von Linking, bei der mehrere .S-Dateien (z. B. Bibliotheken) einfach konkatenativ zusammengeführt werden. Das bedeutet: Alle Dateien werden wie ein großer Quelltext behandelt und gemeinsam assembliert. 
Dies ist kein echtes Linking, sondern eine textuelle Integration. Labels und Sprungziele werden zwar aufgelöst, aber ohne Modulgrenzen zu erkennen. Es gibt keine Relokation, keine symbolische Trennung und keine Auswahl, welche Funktionen aus Bibliotheken tatsächlich verwendet werden. 
Im Gegensatz dazu arbeiten herkömmliche Linker mit Objektdateien (.O), die bereits Maschinenbefehle und Symboltabellen enthalten. Es gibt zwei Hauptarten:
- statische Bibliotheken: 
Der Code wird zur Linkzeit physisch in das ausführbare Programm eingefügt, wie passende Puzzlestücke. 
-> Der Binärcode wird Teil der finalen Binary. 
- Dynamische (Shared) Bibliotheken: 
Funktionen werden nicht eingebettet, sondern zur Laufzeit aus externen Bibliotheken im Speicher geladen. 
-> Nur Referenz auf Speicheradressen befinden sich in Binary. 
Unser Ansatz ist dadurch leichtgewichtig und verständlich, aber ohne die Flexibilität, Modularität oder Wiederverwendbarkeit echter Linker. 

### Calling Convention:
Die Standard-RISC-V Calling Convention nutzt a0–a7 für Argumente und Rückgaben, t0–t6 als caller-saved temporaries und s0–s11 als callee-saved Register. Die Rücksprungadresse liegt in ra (x1), der Stack wird über sp (x2) verwaltet. Dies ermöglicht strukturierte Stack-Frames, Rekursion, variadische Funktionen und automatische Registersicherung durch Compiler/Linker.

Unsere minimale Convention vereinfacht dieses Modell: x1–x5 dienen als Argumente und Rückgabewerte (caller-saved), x6–x19 sind callee-saved, x20–x30 werden als temporäre caller-saved Register genutzt, und die Rücksprungadresse liegt in x31. Es gibt keinen Frame-Pointer und keine explizite Stack-Verwaltung.

Diese Vereinfachung reduziert Komplexität, birgt aber Risiken: Ohne Stack-Frames können rekursive oder variadische Funktionen nicht sicher verwendet werden, und Registerwerte können bei verschachtelten Aufrufen verloren gehen. Außerdem fehlt Compiler-Unterstützung für automatische Sicherung.

Zur Lösung empfiehlt sich ein konventioneller Ansatz mit Frame-Pointer, klarer Trennung von caller-/callee-saved Registern und optionalem Shadow Space. So können Compiler Stack-Frames korrekt verwalten und robuste Programme mit Rekursion und Multitasking unterstützen.

## Quellen: 
https://medium.com/@dkwok94/the-linking-process-exposed-static-vs-dynamic-libraries-977e92139b5f 23.07.2025 21:00
https://eng.libretexts.org/Courses/Delta_College/C___Programming_I_(McClanahan)/01%3A_Building_and_Running_C_Code/1.07%3A_Linking_and_Libraries 23.07.2025 21:00