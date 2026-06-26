PROJEKTOWANIE EFEKTYWNYCH ALGORYTMÓW - PROJEKT 1
Problem Komiwojażera (TSP)

Autor: Mateusz Brokos
Nr albumu: 275647

1. ZAWARTOŚĆ ARCHIWUM
W głównym katalogu znajdują się:
- PEA1.exe      - skompilowany plik wykonywalny (wersja Release /MT).
- config.txt     - główny plik konfiguracyjny sterujący programem.
- *.tsp / *.atsp - instancje testowe (w fodlerze data).
- sprawozdanie.pdf/txt     - sprawozdanie z badań i analizy algorytmów.
- README.txt     - niniejsza instrukcja.

Katalogi pomocnicze:
- /src/          - kod źródłowy programu (C++).
- /data/         - dane dla programu
2. URUCHOMIENIE PROGRAMU (CZYSTY WINDOWS)

Program został skompilowany statycznie. Do jego uruchomienia nie jest 
wymagane środowisko Visual Studio ani dodatkowe biblioteki DLL.

Aby uruchomić program:
1. Upewnij się, że plik `PEA1.exe` i plik `config.txt` znajdują się w tym samym katalogu.
2. Otwórz plik `config.txt` i dostosuj parametry (instrukcja poniżej).
3. Zapisz plik konfiguracyjny.
4. Uruchom `PEA1.exe`.
5. Wyniki obliczeń (koszt, czas, trasa) pojawią się w oknie konsoli.

3. KONFIGURACJA (config.txt)
Program wczytuje ustawienia bezpośrednio z pliku `config.txt`.

Przykładowa zawartość pliku config.txt:
FILE_PATH=data/pr226.tsp
ALGORITHM=RAND

Dostępne parametry ALGORITHM:
- BF   (Brute-Force - przegląd zupełny, zalecane max n=13)
- NN   (Nearest Neighbor - algorytm zachłanny)
- RNN  (Repetitive Nearest Neighbor - NN ze wszystkich wierzchołków)
- RAND (Algorytm losowy - zwraca najlepszy wynik z 10 000 iteracji)

[UWAGA DO ALGORYTMU RNN]:
Zgodnie z wymogami projektu, RNN obsługuje mechanizm rozgałęzień 
w przypadku remisów wagowych (branching). Dla dużych instancji 
z wieloma remisami (np. pr226.tsp z TSPLIB), czas wykonania gwałtownie 
rośnie z powodu eksplozji drzewa rekurencji.