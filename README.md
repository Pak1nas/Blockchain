# Supaprastinta blokų grandinė – v0.1

C++17, g++ ir standartinė biblioteka. Paleidimas iš projekto aplanko per PowerShell
```powershell
g++ -std=c++17 -O2 main.cpp hash.cpp user.cpp transaction.cpp block.cpp chain.cpp -o blockchain.exe
.\blockchain.exe
```
Programa perrašo data/users.csv ir data/transactions.csv pradiniais duomenimis.

## Mažas testas
```powershell
g++ -std=c++17 -O2 tests/test.cpp hash.cpp user.cpp transaction.cpp block.cpp chain.cpp -o check.exe
.\check.exe
```
A, B ir C turi po 100. A siunčia B 70, tas pats įrašas kartojasi, paskui A bando siųsti C 60. Priimamas vienas mokėjimas. Lieka 30, 170 ir 100. Tikrinamas ir sugadintas blokas, pakartotinis mokėjimas bei maišos pakartojamumas.

## Veikimas

Naudojama [pirmojo darbo maiša](https://github.com/Pak1nas/maisos-funkcija/tree/cb6335119c1ae474d283134382a27e5846f7e62f). Rezultatas yra 64 didieji hex simboliai. Tekstas koduojamas UTF-8 be eilutės pabaigos, skaičiai dešimtainiai.

Vartotojas turi vardą, imituojamą viešąjį raktą ir sveiką balansą nuo 100 iki 1 000 000. Naudojamas mt19937. Vartotojų ir maišymo seed yra 12345 (atskiri generatoriai), transakcijų 54321. Skirtingos standartinės bibliotekos gali parinkti kitokią seką.

Transakcijos ID gaunamas iš sender|receiver|amount|sequence. Bloko tx_root yra iš eilės sujungtų ID teksto maiša. Antraštės tvarka yra prev_hash|timestamp|version|tx_root|nonce|difficulty. Genesis naudoja 64 nulius, tuščio teksto maišą, versiją 1, laiką ir nonce 0. Jam PoW netaikomas. Modeliuojamas laikas didėja po vieną sekundę.

Iš sumaišyto fondo atrenkama iki 100 mokėjimų naudojant balansų kopiją. Nonce tikrinamas nuo 0 iki 999999, ieškant prefikso 000. Pasiekus ribą sustojama. Blokas iš naujo patikrinamas prieš keičiant balansus. Generatorius kuria taisyklingus įrašus. Nepakankant lėšų mokėjimas atidedamas, nebelikus tinkamų mokėjimų spausdinamos priežastys. Nėra mokesčių ir atlygių.

## Bandomasis paleidimas (Linux, GCC 14.2.0, -O2)
```
Blokas: 1
Transakcijos: 100
Prev hash: 4BC74B260491F8A6EFBB70A5A91A6B0D513F494169ED6038AF6EADC75C36E2F9
Tx root: 4766D69558547EFEEEDAB362A81DE5772984928D7383F269BEE6D371521A65A8
Hash: 000A2193158BEB128EAA92CDB24B0100BD5FE138C19A44125BD379097951FE98
Difficulty: 3
Nonce: 2242
Bandymai: 2243
Kasimo laikas: 0.00169804 s

Vartotojai: 1000
Transakcijos: 10000
Priimta bloku: 100
Itraukta: 9970
Atmesta: 0
Liko: 30
Pradine suma: 506867023
Galutine suma: 506867023
Laikas: 0.774062 s
```
Visiems 30 likusių mokėjimų trūko lėšų.

## Šaltiniai ir DI
VU Blokų grandinių technologijų 2 praktinio darbo sąlyga, 2026 m., 1–3 ir 7 psl.
2026-12-17 ChatGPT (Codex) pagal užduotį ir pateiktą pirmojo darbo kodą padėjo patikrinti maišą, parengė blokų, kasimo, atrankos ir grandinės kodą, testus bei dokumentaciją. Užklausa buvo suskirstyti darbą į mažus paleidžiamus etapus. Bandomieji rezultatai gauti DI darbo aplinkoje.
Papildoma užklausa buvo supaprastinti atranką. Vartotojų ieškoma ciklu, panaudoti ID saugomi set.
