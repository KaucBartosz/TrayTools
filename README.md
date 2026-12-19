# TrayTools

Każdy program działa samodzielnie. Aby go uruchomić, wystarczy jego plik EXE.

| Program | Lewy przycisk | Prawy przycisk |
|---|---|---|
| TrayAudio | Wybór wyjścia audio | Autostart i zakończenie |
| TrayNetwork | Podgląd sieci | Opcje monitora |
| TrayMediaControl | Pauza lub wznowienie | Głośność, autostart i zakończenie |
| TrayProjector | Zastosowanie wybranego trybu | Wybór trybu, automatyka, autostart i polecenia jednorazowe |

## Uruchamiaj z Windows

TrayAudio, TrayMediaControl i TrayProjector mają osobne przełączniki w menu prawego przycisku. Każdy zarządza własnym skrótem w folderze Autostart bieżącego użytkownika. TrayAudio udostępnia tę samą opcję pod obiema ikonami. Przed przeniesieniem programu wyłącz jego autostart i włącz ponownie po przeniesieniu.

## TrayMediaControl

Zielony trójkąt oznacza odtwarzanie dostępne po kliknięciu, niebieskie kreski oznaczają pauzę dostępną po kliknięciu. Program obserwuje sesję wybraną przez system Windows. Odtwarzacz musi udostępniać stan przez systemowe sterowanie multimediami (Windows 10 1809 lub nowszy). Bez sesji program pokazuje trójkąt i po kliknięciu wysyła systemowy klawisz odtwarzania/pauzy. Nie analizuje sygnału dźwiękowego.

W menu prawego przycisku włącz „Zmiana głośności za pomocą kółka myszy”. W podmenu „Skok głośności” wybierz od 1 do 10 punktów procentowych na ząbek. Domyślna wartość to 2. Program zapamiętuje wybór dla bieżącego użytkownika. W ciągu sekundy wykonuje tylko pełne kroki do łącznego limitu 20 punktów. Nadmiarowe kroki są pomijane. Zmiana dotyczy sesji aplikacji w mikserze Windows, więc może obejmować kilka kart. Suwak na stronie YouTube lub YouTube Music pozostaje bez zmian. Gdy nie da się jednoznacznie dopasować sesji, poziom pozostaje bez zmian. Program korzysta z tymczasowego systemowego przechwytywania kółka podczas najechania na ikonę. Funkcja jest domyślnie wyłączona.

## TrayProjector

Domyślnie kliknięcie wybiera Duplikuj. W menu można wybrać Rozszerz lub jednorazowo zastosować dowolny z trybów. Zmiana preferencji sama nie przełącza monitorów. Tryby dotyczą całej konfiguracji ekranów Windows.

Opcja „Zastosuj po podłączeniu ekranu” obejmuje każdy nowy ekran zewnętrzny, także zwykły monitor. Jest domyślnie wyłączona. Program zapamiętuje dostępne ekrany przy starcie i włączeniu opcji. Reaguje na zmiany urządzeń i konfiguracji ekranów. Ustawienia są zapisywane w HKCU\Software\TrayTools\TrayProjector.

### Laptopy w salach wykładowych

Aby przywracać obraz również po utracie duplikowania bez odpinania kabla, wybierz „Pilnuj duplikowania na laptopie”. Ta opcja zastępuje zwykły tryb automatyczny. Przy starcie, po wybudzeniu, po zmianach ekranów i dodatkowo raz na minutę program sprawdza, czy ekran laptopa i przynajmniej jeden zewnętrzny ekran mają wspólne źródło obrazu. Podejmuje najwyżej dwie próby naprawy w odstępie co najmniej 30 s przy tej samej utracie duplikowania.

Tryb może ponownie pokazać publiczności pulpit po ręcznej zmianie przez Win+P. Przed wyświetleniem prywatnych materiałów wyłącz pilnowanie w menu. Wybranie „Rozszerz” lub „Rozszerz teraz” w TrayProjector także wyłącza pilnowanie. Ustawienie jest domyślnie wyłączone i zapisywane dla bieżącego użytkownika.

## Budowanie

W katalogu wybranego programu uruchom build.cmd po zamknięciu jego działającej kopii. Wymagany MinGW-w64 x64 z g++ w PATH. TrayMediaControl i TrayProjector korzystają podczas kompilacji ze wspólnego TrayCommon.h. Skrypty test.cmd tych dwóch aplikacji sprawdzają dostęp do sesji lub walidują tryby ekranów bez przełączania odtwarzania i bez zastosowania zmian.
