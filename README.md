# 4 darbas. TaskPort · dizaino darbų užsakymas

Užsakovas nori gauti mobiliosios programėlės maketą, o dizaineris prieš pradėdamas darbą nori matyti rezervuotą atlygį. Sutartis saugo vieno užsakymo 120000000000000000 wei (0,12 vietinio ETH). Trys skirtingi adresai ir kaina nustatomi diegiant. Nuliniai bei sutampantys adresai atmetami.

## Versijos

| Versija | Galimybės | Sutarties testai |
| --- | --- | ---: |
| 4.1 (v0.1) | Išmanioji sutartis ir jos testai be svetainės | 2/2 |
| 4.2 (v0.2) | Svetainė, „MetaMask“ ir operacijų sąnaudų matavimas | 9/9 |
| 4.3 (v0.3) | Įvesties tikrinimas ir ginčo užbaigimas tarpininkui neatsakius per 7 paras | 11/11 |

## Greitas paleidimas „Windows“ sistemoje

Įdiekite „Node.js“ 24 su npm. Pataisytos 4.3 versijos aplanke pasirinkite vieną komandą.

- `.\test.cmd` paleidžia testus.
- `.\run.cmd` paleidžia peržiūrą su vietinėmis paskyromis.
- `.\wallet.cmd` paleidžia demonstraciją su „MetaMask“.

Svetainę atverkite adresu http://127.0.0.1:5173/. Jei terminale rodoma `EADDRINUSE`, prieš kitą paleidimą sustabdykite ankstesnį „TaskPort“ procesą su Ctrl+C. Kaskart paleidus iš naujo sukuriama nauja vietinė grandinė. Jei rodoma klaida `4100`, patikrinkite, ar svetainei suteikta prieiga prie pasirinktos paskyros, ir prijunkite ją iš naujo.

## Dalyviai ir taisyklės

1. Užsakovas rezervuoja tikslią sumą. Kol vykdytojas nepriėmė darbo, užsakovas gali atšaukti užsakymą ir atsiimti visą sumą.
2. Vykdytojas priima užduotį ir per 3 paras pateikia rezultato žymą (1–200 UTF-8 baitų). Nuo termino pabaigos užsakovas gali susigrąžinti atlygį.
3. Po pateikimo užsakovas gali patvirtinti rezultatą arba per 2 paras pradėti ginčą. Laiku nesulaukęs reakcijos, vykdytojas pats paskiria sau visą atlygį. Laikas vertinamas pagal bloko timestamp. Termino veiksmus reikia iškviesti.
4. Ginčą sprendžia iš anksto sutartas tarpininkas. Jis skiria vykdytojui 0–100 procentų, likutis tenka užsakovui. Pinigų tarpininkas negauna.
5. Baigus paskirstymą kiekvienas pasiima tik savo dalį. Sutartis prieš pervedimą išvalo kreditą. Nepavykus pervedimui EVM atkuria būseną. Įvykiai Changed, Allocated ir Withdrawn žymi etapus, paskirstymą ir išmokėjimą.

Šis modelis numato kūrybinio darbo peržiūrą, darbo ir peržiūros terminus ir dalinį apmokėjimą kilus ginčui. Rezultato kokybę vertina žmonės. Sutartis negali nustatyti, ar žyma atitinka tikrą failą. Neišsaugokite konfidencialios informacijos, nes tekstai matomi grandinėje. Jei per 7 paras nuo ginčo pradžios tarpininkas neatsako, užsakovas arba vykdytojas gali užbaigti ginčą lygiomis dalimis. Tarpininkas po termino spręsti nebegali. Jei nė vienas dalyvis nepateikia reikiamos transakcijos, būsena pati nepasikeičia.

## Sekų diagrama

```mermaid
sequenceDiagram
    participant A as Užsakovas
    participant S as TaskPort
    participant B as Vykdytojas
    participant J as Tarpininkas
    A->>S: fund · 0,12 ETH
    alt Atšaukta prieš priėmimą
        A->>S: cancel
        A->>S: withdraw
        S-->>A: Grąžinimas
    else Darbas priimtas
        B->>S: accept
        alt Praleistas pateikimo terminas
            A->>S: refundLate
        else Pateikta laiku
            B->>S: submit
            alt Patvirtinta
                A->>S: approve
            else Ginčas
                A->>S: dispute
                alt Per 7 paras
                    J->>S: resolve
                else Tarpininkas neatsako
                    A->>S: closeDispute
                    Note over S,B: Gali kviesti ir vykdytojas
                end
            else Baigėsi peržiūra
                B->>S: claimLate
            end
        end
        opt Paskirta dalis užsakovui
            A->>S: withdraw
            S-->>A: Grąžinta dalis
        end
        opt Paskirta dalis vykdytojui
            B->>S: withdraw
            S-->>B: Atlygis
        end
    end
```

Iki išmokėjimo ETH saugomas sutartyje. Paskirstymas suteikia teisę į išmoką, o withdraw perveda ETH į kviečiančią paskyrą.

## Paleidimas

Bandyta Linux su Node.js 24.24.0, npm 11.21.3, Solidity 0.8.28, Ganache 7.9.2, ethers 6.13.5. EVM Shanghai, optimizatorius 200. Windows PowerShell naudokite Node.js 24.x su npm. Komandas vykdykite ten, kur yra package.json.

```powershell
npm.cmd ci
npm.cmd test
npm.cmd start
```

Terminale paeiliui įrašykite tris skirtingus viešus 0x adresus. Naudokite tik vietiniam bandymui skirtas paskyras. Scenarijus paleidžia vietinę grandinę, kiekvienai paskyrai perveda po 10 bandomųjų ETH, sukompiliuoja ir įdiegia sutartį, įrašo deployment.json. Jokios atkūrimo frazės ar privačių raktų nereikia. RPC http://127.0.0.1:8545, chain ID 31337, valiuta ETH. Vietinis tinklas veikia tik kol atidarytas terminalas. Ctrl+C ir pakartotinis paleidimas sukuria naują tuščią grandinę. Po perkrovimo atnaujinkite naršyklės puslapį. Jei senos paskyros MetaMask prisimena ankstesnį nonce, naudokite naujas laboratorines paskyras.

`npm.cmd run preview` parenka automatines vietinio mazgo paskyras. Jos tinka automatiniams bandymams. Interaktyviai demonstracijai per MetaMask naudokite start. Įspėjimas apie µWS ir perėjimą prie Node.js realizacijos bandymams nesutrukdė.

## Patikra ir šaltiniai

v0.1 testai patikrina sėkmingą eigą, pakartotinį išmokėjimą ir svetimos paskyros bandymą priimti darbą. Praėjo 2 iš 2.

VU 4 praktinio darbo sąlyga, 2026 m. [Solidity](https://docs.soliditylang.org/en/latest/), [ethers](https://docs.ethers.org/v6/), [Ganache](https://github.com/trufflesuite/ganache), [MetaMask](https://docs.metamask.io/wallet/reference/provider-api/), [Ethereum gas](https://ethereum.org/en/developers/docs/gas/).

DI įrankiai buvo naudoti dokumentacijos kurimui bei saltinių radimui.

## MetaMask ir svetainė nuo v0.2

1. Įdiekite naršyklės MetaMask plėtinį ir paruoškite 3 atskiras testines paskyras. Nukopijuokite kiekvienos viešą adresą. Patogu jas pavadinti U, V, T. Nesiųskite tikro ETH.
2. Paleiskite aukščiau nurodytas komandas arba dukart spustelėkite windows.cmd. Kai terminalas paprašys, įklijuokite po vieną adresą ir spauskite Enter. Pirma U, tada V, tada T. Kol vyksta demonstracija, palikite terminalą atidarytą.
3. Atverkite http://127.0.0.1:5173 tame pačiame kompiuteryje. Pasirinkite „Prijungti MetaMask“ ir leiskite svetainei matyti visas tris paskyras. Patvirtinkite vietinį tinklą TaskPort Local. Jei reikia, pridėkite jį ranka pagal aukščiau pateiktą RPC, ID ir ETH simbolį. Jei tokiu pačiu ID jau turite tinklą, patikrinkite jo RPC.
4. Adresas ir ABI po diegimo perduodami per /deployment.json. Sąsaja duomenis skaito per vietinį RPC. Rašymui naudoja EIP-1193 teikėją ir aktyvią piniginę. Po operacijos laukiama kvito. Kitame lange atlikus veiksmą galima paspausti „Atnaujinti“. Paskyra keičiama pačiame plėtinyje.
5. Vienoje sutartyje yra vienas užsakymas. Kiekvieną nepriklausomą scenarijų pradėkite nauju paleidimu. Jei norite išbandyti kelis scenarijus išlaikydami tą pačią grandinę, naudokite atskirų sutarčių automatinius testus.

| Veiksmas | Solidity funkcija | Leidimas |
|---|---|---|
| Rezervuoti | fund | U, tiksliai 0,12 ETH |
| Atšaukti | cancel | U iki priėmimo |
| Priimti | accept | V po rezervavimo |
| Pateikti | submit | V per 3 paras |
| Patvirtinti | approve | U po pateikimo |
| Ginčyti | dispute | U per 2 paras |
| Paskirstyti | resolve | T per 7 paras nuo ginčo pradžios |
| Padalyti po lygiai | closeDispute | U arba V praėjus 7 paroms |
| Susigrąžinti | refundLate | U pasibaigus darbo terminui |
| Paskirti sau | claimLate | V pasibaigus peržiūrai |
| Atsiimti | withdraw | Paskyra su teigiamu kreditu |

### Demonstracijos planas ir rankinė patikra

„Windows 11“ su „MetaMask“ patvirtintas 0,12 ETH rezervavimas 5 bloke. Operacija sunaudojo 47 746 gas. Sutartyje buvo 0,12 ETH, o užsakovas tuo metu galėjo atsiimti 0 ETH. Likusių veiksmų patikra su plėtiniu neužfiksuota. Toliau pateikti demonstracijos scenarijai.

- U pradeda rezervavimą, MetaMask lange atmeta operaciją. Rodoma atšaukimo žinutė ir lieka 0 ETH.
- U patvirtina mokėjimą. Pasirinkus V atsiranda priėmimo mygtukas. T šiuo metu jokio paskirstymo atlikti negali.
- V priima ir pateikia „Maketas v1“. U patvirtina. V atsiima 0,12 ETH. Likutis sutartyje 0.
- Naujas paleidimas. U rezervuoja, atšaukia ir atsiima visą sumą.
- Naujas paleidimas. U rezervuoja, V priima ir pateikia darbą, U pradeda ginčą, T nurodo 65. V atsiima 0,078 ETH, U atsiima 0,042 ETH.
- Perjungus tinklą rodoma klaida ir išjungiami rašymo veiksmai. Grįžus į 31337 jie atkuriami.

### Ekranvaizdžiai

Chromium ir vietinė sutartis. Paskyrų pasirinkimas bei atmetimas automatizuoti su bandomuoju EIP-1193 teikėju, susietu su Ganache. Tai programos ekranai be tikro plėtinio lango.

![Rezervavimas](docs/pradzia.png)
![Pateikimas](docs/darbas.png)
![Ginčas](docs/gincas.png)

[390 px pločio telefono vaizdas](docs/telefonas.png)

v0.2 praėjo 9 iš 9 sutarties testų. Be pradinių testų tikrinti netinkami dalyviai, sumos, duomenys, tvarka, grąžinimas, ginčas ir abiejų terminų pabaiga. Chromium per vietinį RPC patvirtinta pagrindinė eiga, ginčas su dviem išmokomis ir atšaukimas. Taip pat imituotas netinkamas tinklas bei piniginės atsisakymas. DI pagalba apėmė sąsajos, automatinių testų ir analizės rengimą.

## Gas tyrimas

Vykdykite `npm.cmd run gas`. Kiekvieną kartą sukuriama nauja Ganache 31337 grandinė. Naudojama ta pati sutartis kaip DApp, 0,12 ETH užsakymas, žyma „Maketas v1“. Scenarijus skaito eth_getTransactionReceipt laukus gasUsed ir effectiveGasPrice. [Išsaugoti matavimai](docs/gas.json) yra v0.3 sėkminga eiga. [Ankstesni v0.2 kvitai](docs/gas-v02.json) saugomi atskirai. Komanda pakeičia failą naujo paleidimo rezultatu. Skirtingų paleidimų adresai ir maišos keičiasi.

| Veiksmas | Pokytis | gasUsed |
|---|---|---:|
| fund | Būsena ir sutarties ETH balansas | 47 746 |
| accept | Vykdymo būsena ir terminas | 50 600 |
| submit | Rezultato tekstas, būsena ir peržiūros terminas | 56 803 |
| approve | Vykdytojo kreditas, galutinė būsena, išvalomas terminas | 54 587 |
| withdraw | Kreditas išvalomas ir pervedamas ETH | 29 969 |

Šiame bandyme submit kainavo daugiausia. Įrašomas naujas tekstas, atnaujinamas terminas ir būsena. withdraw apdoroja vieną kreditą, o saugyklos išvalymas gali sumažinti mokestį. Rezultatai priklauso nuo saugyklos būsenos, duomenų ilgio ir EVM versijos.

Rezervavimo tinklo mokestis yra 47 746 × 980 010 690 = 46 791 590 404 740 wei. Atskirai sutartyje rezervuota 120 000 000 000 000 000 wei. Užsakovas moka abi sumas skirtingais tikslais.

Pabaigoje eth_call iškviečia stage() ir grąžina 5 (Finished). Mazgas apskaičiuoja atsakymą vietoje, nieko neįrašo į bloką ir iš vartotojo nenuskaičiuoja transakcijos mokesčio. fund keičia būseną ir įrašomas į bloką.

## v0.3 peržiūra ir palyginimas

2026-12-17 · ChatGPT (Codex). Užduoties prašymas buvo parengti ketvirtą darbą kaip ankstesnius, paprastais atskirais etapais. Išsaugota v0.2 žyma. Peržiūrai naudoti sutarties, testų, sąsajos failai ir užduoties 3–7 skyrių reikalavimai. DI naudotas ir iki v0.2.

**Ką daryti, jei tarpininkas neatsako?** v0.2 ginčas galėjo tęstis neribotai. v0.3 įrašomas septynių parų terminas. Po jo viena iš dviejų šalių gali paskirstyti pinigus po lygiai. Pasirinkta aiški iš anksto žinoma taisyklė. Ji riboja užšaldymo laiką, bet neįvertina realios darbų kokybės ir gali būti nepalanki sąžiningai šaliai. Bet kuriuo atveju vienas dalyvis turi išsiųsti transakciją.

**Kaip išvengti klaidingų užklausų piniginei?** v0.3 sąsaja tikrina 200 UTF-8 baitų ribą ir sveiką procentą nuo 0 iki 100 prieš perduodama užklausą. Tikrinama, ar vis dar aktyvus tas pats adresas. Sutartis toliau pati tikrina duomenis ir teises. Naršyklėje išbandytas 101 proc. pasiūlymas ir 101 raidės „ą“ tekstas (202 baitai). Abu sustabdyti iki pasirašymo. v0.2 šiais atvejais klaidą tekdavo aptikti vėliau.

### Atkuriamas patikrinimas

Abiem versijoms naudojamas identiškas scripts/test.cjs. Kiekvienas testas gauna naują vietinį tinklą, penkias testines paskyras, tas pačias roles, neapmokėtą 0,12 ETH užsakymą ir tuščią sutarties balansą. Adresai pagal nutylėjimą generuojami iš naujo. Norint tiksliai pakartoti santykinį palyginimą, kiekvienoje versijoje po npm ci vykdykite `node --test scripts/test.cjs`. v0.3 papildomai paleiskite `node --test scripts/extra.cjs`.

| Tikrinimas | v0.2 | v0.3 |
|---|---|---|
| Bendras sutarties rinkinys | 9/9 | 9/9 |
| Pavėlavusio tarpininko scenarijus | Nėra užbaigimo termino | 2/2 papildomi testai |
| Ginčo pradžia | Terminas išvalomas | Nustatomas 7 parų terminas |
| Sėkmingos eigos penkių kvitų gasUsed | 239 705 | 239 705 |

Papildomuose testuose laikas pastumiamas 7 paras ir 1 sekundę. Iki termino dalybos atmetamos. Po jo atmetami pašalinis adresas ir pavėluotas tarpininkas. Tikrinamas kiekvienas teisėtas iniciatorius atskirai, pakartojimo draudimas, du kreditai po 0,06 ETH ir nulinis galutinis balansas. Papildomas scenarijus per vietinį RPC taip pat išbandytas Chromium. Pagrindinės eigos gasUsed suma nepasikeitė. Kvitų mokesčiai wei skiriasi dėl skirtingos efektyvios gas kainos.
