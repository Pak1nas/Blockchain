# 1 darbas. Maišos funkcija

Programa iš teksto arba failo apskaičiuoja 256 bitų maišą. Rezultatą sudaro 64 šešioliktainiai simboliai. Vienodi įvesties baitai toje pačioje versijoje visada duoda tą patį rezultatą.

## Paleidimas

Reikia C++17 palaikančio kompiliatoriaus, pavyzdžiui, MinGW g++. Pasirinktos versijos aplanke atidarykite „PowerShell“. Galima paleisti `.\run.cmd` arba kompiliuoti rankiniu būdu.

```powershell
g++ -std=c++17 -O2 main.cpp hash.cpp -o main.exe
.\main.exe
```

Įvedus `abc` ir paspaudus Enter, 1.2 versijos rezultatas yra

```text
BBEEF48612668E61956529478D385902386EB3759A6C16B022A1767F61F0230D
```

Failo pavadinimą galima perduoti kaip argumentą.

```powershell
.\main.exe example.txt
```

Klaviatūros režimu programa skaito vieną eilutę be eilutės pabaigos. Failą ji visą įkelia į atmintį dvejetainiu režimu. Todėl failas su `abc` ir eilutės pabaiga turės kitą maišą nei klaviatūra įvestas `abc`. Įtakos turi ir teksto koduotė.

## Versijos

| Versija | Kas vyksta |
| --- | --- |
| 1.1 (v0.1) | Pirmasis variantas atnaujina keturis 64 bitų skaičius aritmetinėmis ir bitų operacijomis. |
| 1.2 (v0.2) | Pridėtas ciklinis bitų poslinkis, baito pozicija, bendras ilgis ir 12 galutinių maišymo ciklų. |

## Kaip veikia 1.2

1. `main.cpp` perskaito įvestį ir iškviečia `generateHash`. Funkcija deklaruota `hash.h`, o jos kodas yra `hash.cpp`.
2. Pradinės keturių kintamųjų reikšmės yra 10, 21, 15 ir 145.
3. Kiekvienas baitas keičia reikšmes sudėties, atimties, daugybos, XOR ir bitų inversijos operacijomis. Vieno kintamojo rezultatas naudojamas skaičiuojant kitą.
4. `rotl` pasuka bitus į kairę per 13, 29, 41 arba 53 pozicijas. Iš kairės išstumti bitai grįžta į dešinę. Į skaičiavimą įtraukiama ir baito vieta.
5. Apdorojus įvestį įmaišomas jos ilgis baitais ir atliekama 12 ciklų. `ihex` kiekvieną skaičių paverčia 16 simbolių eilute. Sujungus keturias eilutes gaunama galutinė maiša.

## Patikra

Papildomame bandyme naudota 10 000 skirtingų 32 baitų įvesčių. Kiekvienai įvesčiai pakeistas vienas bitas ir suskaičiuota, kiek iš 256 rezultato bitų pasikeitė. Tai padeda įvertinti lavinos efektą.

| Rodiklis | 1.1 | 1.2 |
| --- | ---: | ---: |
| Vidutiniškai pasikeitė bitų | 103,281 | 128,016 |
| Pasikeitusių bitų dalis | 40,34 % | 50,01 % |
| Skirtingų pradinių įvesčių su sutampančia maiša poros | 0 | 0 |
| Pasikeitę bitai lyginant `abc` ir `abb` | 21 | 133 |

Antroje versijoje pasikeitė vidutiniškai pusė rezultato bitų. Tai šios imties rezultatas. Bandymas neįrodo kriptografinio saugumo. Funkcija skirta mokymuisi.

Taip pat patikrintos tuščia įvestis, lietuviškas tekstas, milijono baitų įvestis ir failo skaitymas. Nurodžius neegzistuojantį failą programa baigia darbą su kodu 1.

## Šaltiniai ir DI naudojimas

- VU Blokų grandinių technologijų pirmojo praktinio darbo sąlyga.
- [Projekto kodas ir pakeitimų istorija](https://github.com/Pak1nas/maisos-funkcija).
- [Dešimtainio skaičiaus vertimas į šešioliktainį](https://www.geeksforgeeks.org/cpp/convert-decimal-to-hexadecimal-in-cpp/).

„ChatGPT“ padėjo tobulinti antrąją versiją, atlikti papildomus bandymus ir parengti dokumentaciją.
