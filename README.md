# Supaprastinta blokų grandinė v0.2

Programa sugeneruoja 1 000 vartotojų ir 10 000 mokėjimų. Vienam grandinės aukščiui paruošia penkis blokus ir priima vieną. Viskas vyksta viename procese.

## Paleidimas

Reikia C++17 ir standartinės bibliotekos. PowerShell komandas vykdykite projekto aplanke. Jei g++ nėra PATH, vietoje g++ naudokite `& "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe"`.

Visas rinkinys perrašo pradinius duomenis data/users.csv ir data/transactions.csv.

```powershell
g++ -std=c++17 -O2 main.cpp hash.cpp user.cpp transaction.cpp block.cpp chain.cpp -o blockchain.exe
.\blockchain.exe
```

Mažas pavyzdys ir testai turi atskirą main funkciją. Kompiliuokite be -DNDEBUG.

```powershell
g++ -std=c++17 -O2 test.cpp hash.cpp user.cpp transaction.cpp block.cpp chain.cpp -o check.exe
.\check.exe
```

Testuose A, B ir C turi po 100. A siunčia B 70 ir C 60. Jei pirmas mokėjimas skirtas B, A lieka 30. Jei pirmas skirtas C, A lieka 40. Antram mokėjimui lėšų neužtenka. Testų metu atmetimo pranešimai yra laukiami. Sėkminga pabaiga yra „Visi testai OK“.

## Duomenys

Vartotojo vardas yra User ir jo numeris. Vardo maiša yra imituojamas public_key. Balansas yra sveikasis skaičius nuo 100 iki 1 000 000. Vartotojams ir maišymui naudojami atskiri mt19937 generatoriai su seed 12345, mokėjimams 54321. Skirtingos standartinės bibliotekos gali sugeneruoti kitą seką. Abu CSV įrašomi prieš vykdymą.

Naudojama [pirmojo darbo maiša, cb63351](https://github.com/Pak1nas/maisos-funkcija/tree/cb6335119c1ae474d283134382a27e5846f7e62f). Rezultatas yra 64 didieji hex simboliai. Tekstas koduojamas UTF-8 be eilutės pabaigos. Skaičiai dešimtainiai be papildomų nulių.

- Transakcijos ID gaunamas iš `sender|receiver|amount|sequence`. Numeris unikalus sugeneruotame rinkinyje. ID nepatvirtina siuntėjo tapatybės.
- Antraštės tvarka yra `prev_hash|timestamp|version|tx_root|nonce|difficulty`. Genesis turi 64 nulius vietoje ankstesnės maišos, tuščios įvesties šaknį, formato versiją 1, laiką, nonce ir difficulty lygius 0. Jam PoW netaikomas. Modelio laikas didėja po sekundę.
- Merkle lapai yra ID bloko tvarka. Poros ID dekoduojami į baitus ir sujungiami iš kairės į dešinę. Jų maiša yra kito lygio mazgas. Neporinis mazgas dubliuojamas. Vienas lapas jau yra šaknis.

## Atranka ir kasimas

Fondas atmeta klaidingus duomenis bei dublikatus ir parodo priežastį. Kiekvienas kandidatas gauna tų pačių balansų ir patvirtintų ID kopiją. Iš naujo sumaišius fondą, atrenkama iki 100 mokėjimų. Laikinoje kopijoje kiekvienas mokėjimas iškart pakeičia balansus. Jei pinigų trūksta, mokėjimas lieka fonde. Kai nieko nebegalima atrinkti, programa sustoja.

Kandidatai tikrinami eilės tvarka nuo 1 iki 5. Pirmame rate kiekvienas gauna iki 500 bandymų, paskui riba dvigubėja. Tęsiama nuo kito nonce. Vienam aukščiui skiriama iki 1 000 000 bendrų bandymų. Laimi pirmas suradęs antraštės maišą su prefiksu 000. Nepasiekto kandidato bandymų skaičius yra 0. Išnaudojus ribą programa sustoja.

Prieš priimant tikrinama ankstesnė maiša, versija, transakcijų skaičius, Merkle šaknis, sudėtingumas 3, perskaičiuotas PoW ir visi mokėjimai eilės tvarka. Tik tada pakeičiami balansai ir pašalinami laimėtojo mokėjimai. Mokesčių ir atlygių nėra. Visi kandidatai naudoja vieno proceso būseną. P2P konsensusui trūksta nepriklausomų mazgų, pranešimų tinklu ir grandinės šakų pasirinkimo.

## Patikra

Bandomasis vykdymas Linux, GCC 14.2.0, -O2. Laikas apima konsolės išvestį. Tai vieno paleidimo pavyzdys.

| Testas | Rezultatas |
|---|---|
| 1, 2, 3, 5 lapai, turinio ir tvarkos keitimas | Praėjo |
| Nežinomas gavėjas, tas pats dalyvis, 0, neigiama suma, pakeistas ID | Praėjo |
| Pakartotas ID, lėšų trūkumas, perpildymas | Praėjo |
| Nepilnas blokas, pakeistas turinys, šaknis, prev_hash, versija, PoW ir difficulty | Praėjo |
| Penki kandidatai, vienas patvirtinimas, balansų patikra | Praėjo |

```text
Kandidatu bandymai: 500 500 285 0 0 
Laimejo kandidatas: 3

Blokas: 1
Transakcijos: 100
Prev hash: 4BC74B260491F8A6EFBB70A5A91A6B0D513F494169ED6038AF6EADC75C36E2F9
Tx root: E2F7A63D4D6076DED853EF6BE493E462D57393564AF5684B2F015E87D0D55B2A
Hash: 0009658E095856E7C25F9D402F8C211E148D0A477FD39274537CB53C57945102
Difficulty: 3
Nonce: 284
Laimetojo bandymai: 285
Visu kandidatu kasimo laikas: 0.000915053 s

Vartotojai: 1000
Transakcijos: 10000
Priimta bloku: 100
Itraukta: 9969
Atmesta: 0
Liko: 31
Pradine suma: 506867023
Galutine suma: 506867023
Laikas: 1.86575 s
```

Visiems 31 likusiam mokėjimui trūko lėšų. v0.2 naudojama kaip atskaitos versija kitam palyginimui.

## Šaltiniai ir DI naudojimas

DI buvo naudotas klaidų aiškinimuisi, sintaksės prisiminimui ir README filo kurimui

