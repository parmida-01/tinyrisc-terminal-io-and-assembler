# Beschreibung der Aufgabe:
Ziel des Projekts war die Erweiterung der TinyRISC-CPU um Peripherieunterstützung zur Textausgabe über ein simuliertes Terminal. Dazu wurde ein Memory-Mapped TERMINAL-Modul entwickelt, das Schreibzugriffe an eine feste Adresse als Zeichen interpretiert und ausgibt. Zur vereinfachten Nutzung wurden Standardbibliotheken mit print-Funktion sowie eine einfache Calling Convention für Funktionsaufrufe eingeführt. Zusätzlich wurde der TinyAssembler erweitert: Er unterstützt nun die jal-Instruktion, verarbeitet Labels und ermöglicht einfaches Linking externer Libraries. Über ein C/C++-Rahmenprogramm lassen sich Terminal-Ausgabe und Latenz mittels CLI-Optionen wie --terminal-file und --latency konfigurieren und testen.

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
Jedes I/O-Gerät bekommt dafür eine feste Adresse im regulären Speicherbereich zugewiesen. Wenn die CPU auf solche Adressen zugreift, liest oder schreibt sie damit effektiv auf das jeweilige Gerät.
Eine Alternative zu Memory-Mapped-I/O-Systemen (MMIO) ist Port-Mapped I/O (PMIO), bei der I/O-Geräte über einen eigenen Adressraum und spezielle Befehle (IN, OUT) angesprochen werden. Diese Methode trennt Speicher- und I/O-Zugriffe strikt, ist aber weniger flexibel und heute seltener in modernen Architekturen. 

### Linking: 
Linking verbindet verschiedene Code-Module zu einem ausführbaren Programm, indem symbolische Verweise aufgelöst und Programmbestandteile korrekt zugeordnet werden.

Im TinyAssembler erfolgt Linking vereinfacht: Mehrere .S-Dateien werden einfach aneinandergereiht und gemeinsam assembliert, ohne echte Modulgrenzen, Relokation oder symbolische Trennung. Labels werden aufgelöst, aber es gibt keine Auswahl der tatsächlich genutzten Funktionen.

Herkömmliche Linker arbeiten mit Objektdateien (.O), die Maschinenbefehle und Symboltabellen enthalten. Statische Bibliotheken werden zur Linkzeit in die finale Binary eingefügt, während dynamische Bibliotheken erst zur Laufzeit geladen werden.

Der TinyAssembler-Ansatz ist einfach und leicht verständlich, aber weniger flexibel und modular als klassische Linker.


### Calling Convention:
Die Standard-RISC-V Calling Convention nutzt a0–a7 für Argumente/Rückgaben, t0–t6 als caller-saved und s0–s11 als callee-saved Register. Rücksprungadresse ist ra (x1), Stack über sp (x2) verwaltet, was Rekursion, variadische Funktionen und automatische Registersicherung ermöglicht.

Unsere minimale Convention verwendet x1–x5 für Argumente/Rückgaben (caller-saved), x6–x19 callee-saved, x20–x30 temporäre caller-saved Register, Rücksprungadresse in x31. Es gibt keinen Frame-Pointer oder Stack-Verwaltung.

Das vereinfacht, verhindert aber sichere Rekursion/variadische Funktionen und automatische Sicherung. Ein konventioneller Ansatz mit Frame-Pointer und klarer Registertrennung ist empfehlenswert für robuste Programme.

# Analyse: 
Zur Performanceanalyse wurden Gesamtzyklen, Memory- und Terminal-Wartezyklen sowie CPI gemessen. Die CPU zeigte mit ~118 CPI (inkl. Latenz) und starker Memory-Blockierung ineffiziente Ausführung. Ursachen sind fehlendes Pipelining, keine Cache-Simulation und strikt in-order Verarbeitung – im Vergleich deutlich langsamer als reale RISC-V-Kerne.

## Quellen: 
1. GeeksforGeeks. (2025, 17. Juli). Memory Mapped I/O and Isolated I/O.
Abgerufen von https://www.geeksforgeeks.org/computer-organization-architecture/memory-mapped-i-o-
and-isolated-i-o/
2. Bogotobogo. (2025, 18. Juli). Memory Mapped I/O vs Port Mapped (Isolated) I/O.
Abgerufen
von https://www.bogotobogo.com/Embedded/memory_mapped_io_vs_port_mapped_isolated_io.php
3. Zhang, X. (2025, 23. Juli). Linking Notes.
Abgerufen von https://people.cs.pitt.edu/~xianeizhang/notes/Linking.html
4. Kwok, D. (2025, 23. Juli). The Linking Process Exposed: Static vs Dynamic Libraries. Medium.
Abgerufen von https://medium.com/@dkwok94/the-linking-process-exposed-static-vs-dynamic-
libraries-977e92139b5f
5. LibreTexts. (2025, 23. Juli). Linking and Libraries.
Abgerufen
von https://eng.libretexts.org/Courses/Delta_College/C___Programming_I_(McClanahan)/01%3A_Buildin
g_and_Running_C_Code/1.07%3A_Linking_and_Libraries
6. Volume I: RISC-V User-Level ISA V2.1draft Chapter 18 Calling Convention Abgerufen von
https://riscv.org/wp-content/uploads/2024/12/riscv-calling.pdf
7. Djupdal et al., Optimizing Energy Efficiency in Subthreshold RISC-V Cores, NTNU Abgerufen von
https://arxiv.org/abs/2502.06588v1