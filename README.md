# Bitcoin duomenų analizė

VU, 3 papildomas darbas. Šis aplankas yra atskiras antro darbo demonstracinis modulis. Jame yra Merkle skaičiavimas, Bitcoin Core regtest laboratorija ir trys Python RPC programos. Ankstesnė grandinė bei jos maišos režimas nekeičiami.

## Kaip išbandyti

Trys dalys vykdomos tame pačiame projekte. Pirmoje dalyje skaičiuojama Merkle šaknis, antroje kuriamas vietinis mokėjimas, trečioje nagrinėjama transakcija ir ją patvirtinęs blokas.

| „PowerShell“ komanda | Ką patikrina |
| --- | --- |
| `.\run.cmd` | Sukompiliuoja C++ programą ir paleidžia penkis testus be veikiančio mazgo. |
| `.\windows.cmd` | Atlieka vietinę patikrą, paruošia „Bitcoin Core“ ir paleidžia `regtest` laboratoriją. |

„Windows 11“ aplinkoje praėjo visi 5 testai – `test_header`, `test_legacy`, `test_merkle`, `test_payment` ir `test_witness`. „Windows“ bandymas su mazgu sustojo GPG parašo tikrinimo metu. Jei rodoma `No public key`, patikrinkite `where.exe gpg` išvestį ir naudokite „Gpg4win“ vietoje „Git“ komplekte esančios GPG programos. Parašo patikros nepraleiskite.

### Kur ieškoti rezultatų

Po sėkmingo visos laboratorijos paleidimo atverkite `results/ATASKAITA.md`. Palyginkite `before.json` ir `after.json`, o mokėjimo duomenis tikrinkite `payment.json` bei `transaction.json`. Prieš pakartotinį paleidimą ankstesnius rezultatus galima išsaugoti kitu vardu.

```powershell
if (Test-Path .\results) { Rename-Item .\results ("results_" + (Get-Date -Format "yyyyMMdd_HHmmss")) }
```

## Paleidimas Windows 11 x64

Reikia Python 3.10 ar naujesnės 3.x versijos su venv, Gpg4win ir MinGW gcc/g++ su C++17 (tinka Code::Blocks MinGW). Projekto kelyje venkite OneDrive sinchronizavimo. Pirmą kartą reikės interneto atsisiųsti oficialų Bitcoin Core 32.1 ZIP. Paleiskite windows.cmd iš šio katalogo arba atlikite šias PowerShell komandas.

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe build.py
.\.venv\Scripts\python.exe test_offline.py
.\.venv\Scripts\python.exe setup_core.py
.\.venv\Scripts\python.exe lab.py --hold
```

Skriptas išskleidžia tik bitcoind.exe ir bitcoin-cli.exe į vartotojo MIF-BTC-tools katalogą. Atskiras naujas MIF-regtest-* katalogas sukuriamas namų aplanke, už projekto ribų. Į jį rašoma grandinė, vietinės piniginės ir autentifikavimo duomenys. Ankstesni katalogai paliekami. Jei 18443 užimtas, patikrinkite savo ankstesnį terminalą ir debug.log. Nekelkite duomenų katalogo ar įrankių katalogo į GitHub.

Kol lab.py laukia Enter, tame pačiame projekto aplanke antrame PowerShell lange galima gyvai parodyti užklausas.

```powershell
.\.venv\Scripts\python.exe rpc_example.py
.\.venv\Scripts\python.exe rpc_transaction.py
.\.venv\Scripts\python.exe rpc_block.py
```

Paspaudus Enter pirmame lange sustabdomas laboratorijos procesas. Prieš kitą pilną bandymą pervadinkite results, pvz., results-01. CLI ir Python naudoja tą patį tinklą, katalogą, vietinį cookie ir RPC 18443. Python naudoja subprocess ir bitcoin-cli, nes kartu su Core gautas klientas pats tvarko cookie, piniginių maršrutus ir argumentų tipus. Bibliotekos python-bitcoinlib nereikia. JSON skaičiai skaitomi kaip Decimal, pinigai skaičiuojami sveikais satoshi.

## 1. Merkle

Naudojamas [libbitcoin-system version3 šaltinis](https://github.com/libbitcoin/libbitcoin-system/tree/a012c9b7219fb2b85ecbc981a4982eecdd37263a/src/math/external), commit a012c9b7219fb2b85ecbc981a4982eecdd37263a. Kataloge libsrc yra originalūs sha256.c, zeroize.c ir jų antraštės su autorių licencijomis. Windows variante kompiliuojamas šis šaltinio poaibis ir dukart kviečiama SHA256_, kaip bibliotekos [hash.cpp](https://github.com/libbitcoin/libbitcoin-system/blob/a012c9b7219fb2b85ecbc981a4982eecdd37263a/src/math/hash.cpp). Visos C++ bibliotekos šis variantas nesusieja. Turint įdiegtą pilną šio commit biblioteką, naudokite python build.py --full, kad būtų kviečiama vieša libbitcoin::bitcoin_hash funkcija. Paketą patikrinkite su pkg-config --modversion libbitcoin-system.

```bash
gcc -O2 -c libsrc/sha256.c -o sha256.o
gcc -O2 -c libsrc/zeroize.c -o zeroize.o
g++ -std=c++17 -O2 merkle.cpp sha256.o zeroize.o -o merkle.exe
# Alternatyva su iš anksto įdiegta visa biblioteka
g++ -std=c++17 -O2 -DFULL_LIBBITCOIN merkle.cpp $(pkg-config --cflags --libs libbitcoin-system) -o merkle.exe
```

VU užduoties 2 psl. keturi txid yra block100000.txt pirmose keturiose eilutėse, penktoji yra etalonas. Skaičiuojama iš txid įskaitant coinbase. Kiekvienas ID apverčiamas baitais, 32 + 32 baitų porai taikomas dvigubas SHA256. Kiekviename nelygiame lygyje dubliuojamas paskutinis mazgas. Vienas lapas jau yra šaknis, tuščias sąrašas atmetamas. Rezultatas apverčiamas į RPC tvarką.

Linux, Python 3.12.16, GCC/G++ 14.2.0, -O2. Patikrinta su Libbitcoin šaltinio poaibiu ir nepriklausomai su hashlib. Bloko 100000 šaknis sutapo su PDF – f3e94742aca4b5ef85488dc37c06c3282295ffec960994b2c0d5ac2a25a95766. Tikrinti 1, 2, 3, 4, 5 lapai, blogas ilgis, simboliai, tuščias sąrašas, sukeisti bei pakeisti lapai ir atvirkštinė tvarka. Šie testai nepatvirtina mainnet grandinės būsenos.

Papildomas reikalaujamas palyginimas su mainnet RPC atliekamas turint jau veikiančią numatytojo katalogo pagrindinio tinklo prieigą per python mainnet.py. Programa tik skaito getblockhash 100000 ir getblockheader. Jei dėstytojas pateikė dekoduotą getblockheader JSON, vykdykite python mainnet.py antraste.json ir nurodykite jos kilmę. Nereikia pradėti visos grandinės sinchronizavimo. Regtest bandymo metu rpc_block.py tikrina C++ šaknį pagal realų bloką, jeigu merkle.exe yra aplanke.

## 2. Mazgas ir mokėjimas

Patikros failų kilmė – [viešasis raktas](https://github.com/bitcoin-core/guix.sigs/tree/main/builder-keys) ir [32.1 pasirašytos sumos](https://github.com/bitcoin-core/guix.sigs/tree/main/32.1/fanquake). setup_core.py tikrina GPG parašą ir pirminį Michael Ford rakto atspaudą E777299FC265DD04793070EB944D35F9AC3DB76A, tada tikrina ZIP SHA256. Prieš paleidžiant palyginkite atspaudą su [oficialiomis instrukcijomis](https://bitcoincore.org/en/download/). Patikrintas vienas pasirašytojas. Į verify įtrauktas tik viešasis raktas. Jei GPG patikra nepavyksta, patikrinkite laikrodį, raktą ir failų vientisumą.

Naujame izoliuotame regtest mazge 0 ryšių ir senas paskutinio bloko laikas yra galimi, nes blokai kuriami vietine komanda ir išorinių kaimynų nereikia. getnetworkinfo.version parodo programos versiją. Tinklą nurodo getblockchaininfo.chain. Failuose start.json ir current.json saugomos šios užklausos ir UTC laikas.

MIF ir student yra piniginių vardai. Po 101 bloko tikimasi 50 BTC subrendusio atlygio ir 5 000 BTC nesubrendusių lėšų. Prieš siunčiant įrašoma listunspent kopija. Siunčiamas 1 regtest BTC su 2 sat/vB tarifu. Mempool įrašas dar neturi patvirtinimų. Po naujo bloko gavėjo piniginė turi matyti bent vieną. Šie dydžiai patikrinami tiesiogiai. Regtest monetos neturi mainnet vertės.

## 3. Analizė

- rpc_transaction.py gauna hex pagal txid ir blockhash, paskui dekoduoja. Ankstesnės išvestys siejamos pagal txid ir vout. Gavėjas nustatomas pagal adresą, grąža tikrinama per MIF getaddressinfo. Jei adreso nėra, rodoma tuščia reikšmė. Mokestis = įvestys − išvestys, tikrinama prieš absoliučią MIF fee vertę. Tarifas = mokestis sat / vsize.
- Nepriklausomai perskaitomi CompactSize, įvestys ir išvestys. Iš serializacijos pašalinami marker, flag ir witness laukai. txid apskaičiuojamas iš bazinių baitų, wtxid iš visų. Pasirašomas pranešimas priklauso nuo įvesties ir SIGHASH taisyklių. Transakcijos ID savaime nėra leidimas mokėti. Weight = 3 × bazė + visas ilgis. Vsize = (weight + 3) // 4. Bloko riba 4 000 000 WU.
- rpc_block.py sumuoja getblock(hash, 2) išvestis, įskaitant grąžą ir coinbase. Ši suma neparodo ekonominių mokėjimų apimties. Iš laukų atkuriami 80 baitų, tikrinama prieš getblockheader(hash, false) ir apverstą SHA256d. Pakeisto nonce patikra parodo jautrumą pokyčiui. Visas konsensuso taisykles tikrina mazgas.

### Duomenų kilmė ir ribos

[bitcoinjs-lib istoriniai blokai](https://github.com/bitcoinjs/bitcoinjs-lib/blob/213563ff6b6ee363541449ebc0f6927d4d556921/test/fixtures/block.json) pateikia viešus Bitcoin baitus. legacy.hex yra bloko 000000005ee8f3674748276fdc56a0202714d94bde87cd943195cc84cf57caf0 antroji transakcija. Jos bazė ir visas ilgis 258 B, svoris 1032 WU. witness.hex yra bloko 542213 trečioji transakcija (137 B bazė, 247 B visa, 658 WU, 165 vB). Abiejų šaltinio blokų šaknys patikrintos iš transakcijų. Šie pavyzdžiai skirti offline testams. Jei turite paskaitos legacy raw hex, išsaugokite jį lecture.hex ir pridėkite kilmę. Gyvam palyginimui šis failas turi pirmumą. PDF konkretaus paskaitos legacy hex nepateikia.

### Rezultatai ir DI

Gyvo vykdymo rezultatus po sėkmingo paleidimo rasite results/ATASKAITA.md ir JSON failuose. Prieš pateikdami peržiūrėkite ir įkelkite tik laboratorijos įrodymus. Nei piniginių, nei .cookie, nei privačių raktų kelti nereikia. Šios medžiagos parengimo metu patikrinti penki offline testai ir GPG parašas. Gyvas mazgas, mainnet RPC, Windows diegimas ir pilnos bibliotekos režimas šioje aplinkoje nebandyti.

Šaltiniai – [BIP 141](https://bips.dev/141/), [BIP 143](https://bips.dev/143/), [Bitcoin bloko antraštė](https://developer.bitcoin.org/reference/block_chain.html), [Bitcoin Core RPC](https://bitcoincore.org/en/doc/), [Bitcoin Core 32.1](https://bitcoincore.org/bin/bitcoin-core-32.1/), VU 3 praktinio darbo PDF, 1–7 psl.

DI irankiai padėjo implementuoti Merkle medi bei paruošti dokumentaciją

## Palyginimas su antru darbu

[Antro darbo šaltinis](https://github.com/Pak1nas/Blockchain/tree/7a0e92769b2e8c8bae9f5c21bf1e77bf7e8b81c2). Aplanke previous yra hash.cpp ir hash.h kopijos. compare.cpp atkartoja antro darbo poravimą. build.py abiem režimams perduoda tuos pačius keturis 100000 bloko txid. Antro darbo režimui hex raidės paverčiamos didžiosiomis, nes jo tikrintuvas priima tik 0–9 ir A–F. Baitai nuo to nepasikeičia. Antro darbo rezultatas yra 1a8ac6bbc640937020166acd10d76ddf1911308227e4e9057e1ae51531f7db9d. Bitcoin šaknis prasideda f3e94742. Skiriasi ir naudojama maišos funkcija, ir baitų tvarka. Pakartojimo komanda – python build.py. Vietiniai rezultatai išsaugomi build-info.txt.
