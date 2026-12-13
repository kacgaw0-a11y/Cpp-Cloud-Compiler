# Product Manager (C++ / Qt 6)

## Funkcje
- Trzy przyciski menu: Arkusze, Produkty, Wyjdź z programu.
- Dodawanie produktów: nazwa, cena, tryb sztukowy lub częściowy.
- Arkusze z pozycjami, edycją ilości i podsumowaniem.
- Tryb częściowy: klikanie diagramu koła wybiera kolejno 1/4, 1/2, 3/4 i całość.
- Automatyczny zapis danych do pliku JSON w katalogu danych aplikacji.

## Wymagania
- Windows 10/11 lub Linux
- Qt 6 z modułem Widgets
- CMake 3.21+
- Kompilator C++17 (np. MSVC 2022)

## Budowanie w Qt Creator
1. Otwórz `CMakeLists.txt` w Qt Creator.
2. Wybierz zestaw Qt 6 (kit) z kompilatorem.
3. Naciśnij Configure Project, następnie Build i Run.

## Budowanie z terminala
```bash
cmake -S . -B build
cmake --build build --config Release
```

Jeżeli CMake nie odnajduje Qt, ustaw `CMAKE_PREFIX_PATH` na katalog instalacji Qt, np.:
```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Release
```

## Uwaga dotycząca obliczeń
Cena produktu jest traktowana jako cena sprzedaży. Podsumowanie oblicza łączną wartość pozycji. Do wyliczenia rzeczywistego zysku potrzebne jest jeszcze pole kosztu zakupu/produkcji.
