# TrayNetwork 0.3

Natywny monitor sieci dla Windows 10/11 x64. Do uruchomienia wystarczy TrayNetwork.exe.
Język interfejsu jest polski dla polskiego języka wyświetlania Windows, w pozostałych przypadkach angielski.

## Obsługa

- Najedź na ikonę, aby sprawdzić transfer, adres lokalny i wyniki ICMP.
- Lewy przycisk otwiera panel. Kliknij poza nim lub naciśnij Esc, aby go zamknąć.
- Wykres pokazuje ostatnie 60 s na wspólnej skali. Liczba pod wykresem po prawej określa górną granicę. Turkus oznacza pobieranie, fiolet wysyłanie.
- W menu prawego przycisku ustaw motyw panelu i dodatkowe ikony. Ikony pokazują zaokrąglone wartości z mnożnikami k, M, G lub ping w ms. Najedź na ikonę, aby zobaczyć pełny odczyt.
- Środkowy przycisk kopiuje lokalny adres IP.
- Prawy przycisk otwiera menu profili, jednostek, powiadomień, pauzy i wyjścia.
- Pozycja Mb/s przełącza bajty na bity. Jednostki skalują się co 1000.

## Ustawienia w menu

- „Uruchamiaj z Windows” rejestruje bieżący EXE po zalogowaniu użytkownika (HKCU, Run). Domyślnie wyłączone. Wyłącz przed przeniesieniem programu. Inny wpis o tej samej nazwie nie jest nadpisywany. Windows może niezależnie zablokować start w ustawieniach aplikacji.
- „Częstotliwość pomiarów” ustawia odstępy w Eco. Gdy ping wypada wcześniej, program przy tym samym wybudzeniu odświeża także transfer. Dłuższy czas oczekiwania na odpowiedź może opóźnić odczyt.
- Wyłączenie monitorowania pingu pozostawia odczyty transferu w Eco i wyłącza alarmy internetowe. Ultra Eco zawsze pomija ping.
- „Resetuj statystyki” czyści wykres i okno jakości, rozpoczynając pomiary od nowa. Zmiana profilu, włączenie lub wyłączenie pingu i zmiana jego interwału też rozpoczynają nową serię.

## Pomiary domyślne

Eco odczytuje co 5 s liczniki interfejsu wybranego przez trasę do 1.1.1.1.
Ruch obejmuje sieć lokalną. Przy braku trasy IPv4 program próbuje IPv6.
Co 15 s wysyła ping do 1.1.1.1 (IPv6 2606:4700:4700::1111).
Po braku odpowiedzi w ciągu 1500 ms sprawdza 8.8.8.8 (IPv6 2001:4860:4860::8888)
i przyspiesza kolejne próby. Drugi cel służy wyłącznie do diagnostyki.
Przy otwartym panelu oba profile odczytują transfer co sekundę. Częstotliwość pingu pozostaje bez zmian.
Ultra Eco nie wysyła pingów. Po zamknięciu panelu wykonuje ostatni odczyt i wstrzymuje cykliczne pomiary.
Pierwsza wartość po ponownym otwarciu jest średnią od poprzedniego odczytu.

- Szary oznacza pauzę, brak danych lub wyłączony ping.
- Zielony oznacza ping poniżej 80 ms bez strat.
- Żółty oznacza 80–149 ms bez strat.
- Pomarańczowy oznacza co najmniej 150 ms lub minimum 5% nieudanych prób w ostatnich maksymalnie 20 pomiarach głównego celu.
- Czerwony oznacza trzy kolejne odczyty bez aktywnej trasy albo trzy nieudane serie obu pingów przy jednoczesnym braku internetu według Windows.

Jitter to bezwzględna różnica dwóch kolejnych udanych pomiarów.
Czas przerwy liczony jest od potwierdzenia awarii do pierwszej odpowiedzi ICMP.
Blokada ICMP może utrudnić rozpoznanie przywrócenia internetu.

## Konfiguracja

Domyślna ścieżka to %LOCALAPPDATA%\TrayNetwork\TrayNetwork.ini.
Aby użyć trybu portable, utwórz TrayNetwork.ini obok EXE przed startem.
Poniżej ustawienia domyślne. Ustaw UltraEco=1 przed pierwszym startem, aby wyłączyć aktywne testy.

~~~ini
[General]
UltraEco=0
Megabits=0
Notifications=1
Icons=0
Theme=0

[Network]
PingEnabled=1
PingInterval=15000
TransferInterval=5000
Timeout=1500
PingTarget=1.1.1.1
BackupTarget=8.8.8.8
PingTarget6=2606:4700:4700::1111
BackupTarget6=2001:4860:4860::8888

[Thresholds]
WarningPing=80
CriticalPing=150
PacketLoss=5
FailedAttempts=3
~~~

Zmiany ręczne wczytywane są przy starcie. Czasy podaj w ms. PingInterval obsługuje 1000–600000, TransferInterval 1000–60000, Timeout 100–5000. Cele przyjmują adresy IP odpowiedniej rodziny. Progi opóźnienia muszą rosnąć i mieścić się w zakresie 1–5000 ms, PacketLoss 1–100%, FailedAttempts 2–10. Nieprawidłowe wartości zastępują ustawienia domyślne.
Autostart jest odczytywany bezpośrednio z rejestru, niezależnie od trybu portable.

Icons to suma wartości 1 (pobieranie), 2 (wysyłanie), 4 (ping). Ikona stanu jest zawsze aktywna.
Theme przyjmuje 0 (systemowy), 1 (jasny), 2 (ciemny).

## Kompilacja i testy

MinGW-w64 x64 z g++ i windres w PATH. Zakończ działającą kopię przed kompilacją.
Uruchom build.cmd, aby zbudować program. test.cmd sprawdza konfigurację, autostart w osobnym kluczu testowym HKCU, okno próbek, progi i przełączanie pomiarów Ultra Eco.
test.cmd live dodatkowo wykonuje odczyty na aktualnym łączu i wysyła ping.
Wynik -1 oznacza niedostępny pomiar. Test sieci wypisuje odczyty do oceny ręcznej.

Historia, ręczny wybór kart, diagnostyka DNS i bramy oraz kolejne profile są planowane.
