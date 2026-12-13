# Product Manager — Zamówienia i produkcja

Nowa wersja aplikacji Qt 6 / C++17.

## Zasady działania
- Cena wpisywana w katalogu jest zawsze ceną za 1/4 produktu.
- W arkuszu każde zamówienie ma produkt, porcję (1/4, 1/2, 3/4 albo całość), liczbę porcji oraz dane klienta.
- Wymagane jest co najmniej jedno z pól: imię i nazwisko lub telefon.
- Dodanie produktu automatycznie tworzy pustą pozycję tego produktu w arkuszu.
- Można dodawać kolejne pozycje tego samego produktu dla kolejnych klientów.
- „Podlicz produkcję” sumuje wszystkie zamówienia do liczby ćwiartek i ekwiwalentu całych produktów.
- Dane zapisywane są w pliku JSON w katalogu danych aplikacji użytkownika.

## Budowanie w Qt Creator
1. Otwórz `CMakeLists.txt`.
2. Wybierz zestaw Qt 6 z kompilatorem C++17 (np. MSVC 2022 64-bit).
3. Skonfiguruj projekt, zbuduj i uruchom.

## Budowanie z terminala
```bash
cmake -S . -B build
cmake --build build --config Release
```

Jeśli CMake nie wykrywa Qt, wskaż ścieżkę do instalacji Qt:
```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Release
```

## Dane
Aplikacja zapisuje dane w `QStandardPaths::AppDataLocation` jako `data.json`.
Jeśli wykryje starszy format danych, zachowuje katalog produktów, ale nie przenosi starych arkuszy,
ponieważ poprzednia wersja używała innego modelu cen i ilości. Nie przelicza ich po cichu.
