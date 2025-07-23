Beschreibung der Aufgabe:
Ziel des Projekts war die Erweiterung der TinyRISC-CPU um grundlegende Peripherieunterstützung zur Textausgabe über ein simuliertes Terminal. Dafür wurde ein Memory-Mapped TERMINAL-Modul entwickelt, das Eingaben an eine fest definierte Adresse als Zeichen interpretiert und ausgibt. 
Zur vereinfachten Nutzung dieses Features sollten zusätzlich Standardbibliotheken in TinyRISC-Assembler mit einer print-Funktion (und weiteren Funktionen), sowie eine minimalistische Calling Convention eingeführt. Diese erlauben es, Funktionen mit Parametern einheitlich aufzurufen und korrekt zurückzukehren. 
Darüber hinaus musste der vorhandene TinyAssembler erweitert werden, um:
- die Anweisung jal zu unterstützen
- Labels zu verarbeiten
- einen einfachen Linking-Mechanismus bereitzustellen, mit dem externe Libraries eingebunden werden können
Zum Testen und zur Verwendung des Terminals sollten CLI-Optionen wie --terminal-file und --latency pber ein C/C++-Rahmenprogramm konfigurierbar sein.

Aufgabenbereiche: 
Tabitha: Terminal Modul, Erweiterung der CPU um das Modul, Libraries
Für das Projekt wurde das Terminal-Modul als Memory-Mapped I/O-Komponente implementiert, welches Schreibzugriffe auf die Adresse 0xFFFFFFFF abfängt und zur Zeichenausgabe nutzt. Gemäß der Aufgabenbeschreibung werden nur die niederwertigen 8 Bit der Daten (wdata) im Little-Endian-Format verarbeitet. Das Modul unterstützt zwei Ausgabemodi: Direkte Ausgabe auf std::cout oder Zwischenspeicherung in einem Buffer für Dateiausgabe, was über den Parameter terminalToStdout konfigurierbar ist. 
Die Latenzsteuerung wurde strikt umgesetzt, sodass bei jedem Schreibzugriff das ready-Signal für die angegebene Anzahl von Takten(--latency) auf 0 gesetzt wird, um die Synchronisation mit dem Terminal zu gewährleisten. Bei Empfang eines Null-Terminators wird das end-Singal für einen Talt aktiviert und std::cout geflusht.

Literaturrecherche:
Memory Mapping:
Memory Mapping bedeutet, dass es keine speziellen Ein- und Ausgabebefehle gibt. Stattdessen nutzt die CPU normale Speicherbefehle (z.B. LOAD und STORE), um mit I/O-Geräten zu kommunizieren. 
Jedes I/O-Gerät bekommt dafür eine feste Adresse im regulären Speicherbereich zugewiesen. Wenn die CPU auf solche Adressen zugreift, liest oder schreibt sie damit effektiv auf das jeweilige Gerät. (https://www.geeksforgeeks.org/computer-organization-architecture/memory-mapped-i-o-and-isolated-i-o/?)
Eine Alternative zu Memory-Mapped-I/O-Systemen (MMIO) ist Port-Mapped I/O (PMIO), bei der I/O-Geräte über einen eigenen Adressraum und spezielle Befehle (IN, OUT) angesprochen werden. Diese Methode trennt Speicher- und I/O-Zugriffe strikt, ist aber weniger flexibel und heute seltener in modernen Architekturen. (https://www.bogotobogo.com/Embedded/memory_mapped_io_vs_port_mapped_isolated_io.php)