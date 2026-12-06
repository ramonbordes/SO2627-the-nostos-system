# The Nostos System

Projecte de Sistemes Operatius del curs 2026/27. El sistema referencia el viatge de tornada d'Ulisses conegut com *L'Odissea* mitjançant tres tipus de processos:

* **Odysseus**: procés interactiu que representa un vaixell i permet introduir ordres mitjançant una **terminal**. Navega connectant-se i desconnectant-se de les illes.
* **Island**: procés que representa una illa del mar egeu, el seu estoc i les rutes disponibles. Atén processos Odysseus de manera concurrent al seu port.
* **Ithaca**: procés que gestiona les missions d'Odysseus i les recompenses disponibles.

## Autors

Integrants del grup **G24**:

* Ona Brusi i Casadevall - ona.brusi
* Ramon Bordes Margalet - ramonalfred.bordes

## Estructura del projecte

El projecte està organitzat segons la següent estructura de directoris.

```
./
├── island/
│   ├── config/                   fitxers de configuració
│   │   ├── <island.dat>
│   │   └── ...
│   └── data/
│       ├── <Island.db>
│       ├── ...
│       ├── <island_files>/
│       └── ...
│
├── ithaca
│   ├── config/
│   │   ├── ithaca.dat
│   │   └── voyages.dat
│   ├── objects/
│   │   ├── <object.png>
│   │   └── ...
│   └── claims/              ---> generat pel codi TODO
│
├── odysseus/
│   ├── config/
│   │   ├── <odysseus.dat>
│   │   └── ...
│   └── data/
│       ├── <odysseus_files>/       
│       │   ├── stock.dat         fitxers de persistència
│       │   ├── voyage.dat
│       │   ├── <object.png>
│       │   └── ...
│       └── ...
│
├── src/                          Codi Font del projecte
│   ├── common/                   mòduls comuns
│   ├── lib/                      SPHRAGIS
│   ├── island/                   procés Island
│   ├── ithaca/                   procés Ithaca
│   └── odysseus/                 procés Odysseus
│
├── .gitignore
├── Makefile
└── README.md
```

## Configuració

### Odysseus

Els fitxers de configuració d'Odysseus es troben a
`./odysseus/config/`. El format és:

```
<path on guardarà fixters>
<Nom> <IP Ithaca> <PORT Ithaca>
<IP Aeaea> <PORT Aeaea>
<# diners>
<# d'aliments diferents>
<NOM aliment> <QUANTITAT aliment>
...
```

> **Exemple**: fitxer corresponent a l'Odysseus *Polyphemus*: `odysseus/config/polyphemus.dat`.
>
> ```
> ./data/polyphemus_files
> Polyphemus 172.16.214.21 8050
> 172.16.214.20 8051
> 250
> 2
> Barley 40
> DriedFigs 60
> ```

---

### Island

Els fitxers de configuració de les illes es troben a `./island/config`. El
format és el següent:

```
<nom de l'illa>
<directori dels fitxers de l'illa>
<IP> <Port>
<capacitat del port>
--- ROUTES ---
<nom de l'illa> <IP de l'illa> <port de l'illa>
...
```

> **Exemple**: fitxer de configuració de la Illa *Aeaea*: `island/config/aeaea.dat`.
> 
> ```
> Aeaea
> ./data/aeaea_files
> 172.16.214.20 8051
> 2
> --- ROUTES ---
> Scheria 172.16.214.21 8055
> Thrinacia 172.16.214.21 8056
> ```

Els fitxers d'estoc de les illes estan ubicats a `./island/data/`. Són fitxers binaris amb els registres d'estoc que llegeix el procés Island. Segueixen la nomenclatura `<Island>.db` on, per exemple, el d'*Aeaea* seria el fitxer `Aeaea.db`.

---

### Ithaca

Ithaca fa servir 2 fitxers ubicats a `./ithaca/config/`.

El fitxer de configuració general del procés Ithaca: `ithaca.dat`.

```
<nom d'Ithaca>
<directori dels objectes>
<IP d'Ithaca> <port d'Ithaca>
```

El fitxer de configuració de les diferents missions que s'oferiran als processos Odysseus, `voyages.dat`:

```
<NomObjecte> <fitxer> <destinació> <recompensa>
...
```

## Compilació

Per compilar el projecte cal executar la comanda `make` des del *root* del projecte (ubicació del fitxer `Makefile`, junt amb aquest `README.md`).

```bash
make
```

Si es desitja compilar un procés en concret, es podrà fer amb les següents comandes.

```bash
# Compilar Odysseus
make odysseus/Odysseus

# Compilar Island
make island/Island

# Compilar Ithaca
make ithaca/Ithaca
```

Les comandes anteriors generaran els executables `Odysseus`, `Island` i `Ithaca`; respectivament.

> Noti's que els executables esmentats es generen dins dels seus respectius directoris `odysseus/`, `island/` i `ithaca/`. Pel qual caldrà navegar a aquests directoris si es vol iniciar cada procés executant-lo manualment.

Es pot executar `make clean` per eliminar els fitxers `.o` generats i els executables i poder tornar a recompilar el projecte sencer.

```bash
make clean
make
```

## Execució

Com s'ha esmentat prèviament, els 3 executables es generen dins dels seus respectius directoris: `odysseus/`, `island/`, `ithaca/`.

### Odysseus

Cal navegar a `odysseus/` i executar `./Odysseus` passant-li com a **argument** el fitxer de configuracó desitjat `config/<odysseus.dat>`

```bash
cd odysseus/
./Odysseus config/polyphemus.dat 
```

### Island

Cal navegar a `island/` i executar `./Island` passant-li com a **arguments** el fitxer de configuració i d'estoc de la illla: `config/<island.dat>` i `data/<Stock.db>` (en aquest ordre).

```bash
cd island/
./Island config/island/aeaea.dat data/Aeaea.db
```

### Ithaca

Cal navegar a `ithaca/` i executar `./Ithaca` passant-li com a **arguments** els seus fitxers de configuració `config/ithaca.dat` i `config/voyages.dat` (en aquest ordre).

```bash
cd ithaca/
./Ithaca config/ithaca.dat config/voyages.dat
```

---

Per tal de facilitar el testing i la depuració del codi, s'han creat targets al `Makefile` per poder executar alguns processos de manera més àgil, donat que existeixin els seus fitxers de configuració.

```bash
# Executa l'Odysseus Polyphemus, equivalent a:
# cd odysseus/ && ./Odysseus config/polyphemus.dat
make Polyphemus

# Executa la Island Aeaea, equivalent a:
# cd aeaea/ && ./Aeaea config/aeaea.dat data/Aeaea.db
make Aeaea

# Executa Ithaca, equivalent a:
# cd ithaca/ && ./Ithaca config/ithaca.dat config/voyages.dat
make Ithaca
```

| Procés | *targets* |
| ------ | ------- |
| *Ithaca* | `Ithaca` |
| *Odysseus* | `Penelope`, `Polyphemus`, `Telemachus`, `Eumaeus` |
| *Island* | `Aeaea`, `Aeolia`, `Ismarus`, `Ogygia`, `Scheria` `Thrinacia` |

> També existeix la opció d'executar-los amb *valgrind* executant:
> ```
> make vPolyphemus
> make vIsland
> make vIthaca
> ```

---

### Comandes d'Odysseus

A continuació es llisten les comandes que es poden executar a la terminal de qualsevol procés *Odysseus*. Les comandes són **case-insensitive**, no distingeixen entre majúscules i minúscules:

| Comanda | Descripció |
| --- | --- |
| `CONNECT ITHACA` | Connecta amb Ithaca. |
| `LIST VOYAGES` | Mostra les missions disponibles. |
| `ACCEPT <ID>` | Accepta una missió pel seu identificador. |
| `SAIL <Island>` | Navega cap a una illa. |
| `MAP` | Mostra el mapa de rutes. |
| `LIST MARKET` | Mostra el mercat de l'illa actual. |
| `BUY <product> <amount>` | Compra `<amount>` unitats de `<product>`. |
| `SELL <product> <amount>` | Ven `<amount>` unitats de `<product>`. |
| `STATUS` | Mostra l'estat actual d'`Odysseus`. |
| `DELIVER` | Intenta lliurar l'objecte de la missió. |
| `CLAIM` | Reclama la recompensa de la missió. |

---
---

*The Nostos System - 06/12/2026: Ona Brusi, Ramon Bordes*