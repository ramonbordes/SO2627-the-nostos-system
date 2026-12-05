# The Nostos System

Projecte de Sistemes Operatius del curs 2026/27. El sistema modela el viatge
d'Ulisses mitjançant tres tipus de processos:

* **Odysseus**: procés interactiu que representa el vaixell i permet introduir
  ordres.
* **Island**: procés que representa una illa, el seu estoc i les rutes
  disponibles.
* **Ithaca**: procés que gestiona els viatges i les recompenses disponibles.

## Autors

* Ona Brusi i Casadevall
* Ramon Bordes Margalet

## Estructura del projecte

```text
.
├── island/
│   ├── config/
│   │   ├── island.dat
│   │   └── ...
│   └── data/
│       ├── island_files/
│       ├── ...
│       │   
│       ├── Island.db
│       └── ...
├── ithaca
│   ├── config/
│   │   ├── ithaca.dat
│   │   └── voyages.dat
│   └── objects/
├── odysseus/
│   ├── config/
│   │   ├── odysseus.dat
│   │   └── ...
│   └── data/
│       ├── odysseus_files/       
│       │  └── stock.dat          fitxers de persistència
│       └── ...
├── src/
│   ├── common/                   mòduls comuns
│   ├── lib/                      SPHRAGIS
│   ├── island/                   procés Island
│   ├── ithaca/                   procés Ithaca
│   └── odysseus/                 procés Odysseus
├── .gitignore
├── Makefile
└── README.md
```

## Configuració

### Odysseus

Els fitxers de configuració d'Odysseus es troben a
`./odysseus/config/`. El format és:

```text
<path on guardarà fixters>
<Nom> <IP Ithaca> <PORT Ithaca>
<IP Aeaea> <PORT Aeaea>
<# diners>
<# d'aliments diferents>
<NOM aliment> <QUANTITAT aliment>
...
```

Exemple (`odysseus/config/polyphemus.dat`).

```text
./data/odysseus/polyphemus_files
Polyphemus 172.16.214.21 8055
172.16.214.20 8056
250
2
Barley 40
DriedFigs 60
```

### Island

Els fitxers de configuració de les illes es troben a `./island/config`. El
format és:

```text
<nom de l'illa>
<directori dels fitxers de l'illa>
<IP> <port>
<capacitat del port>
--- ROUTES ---
<nom de l'illa> <IP de l'illa> <port de l'illa>
...
```

Exemple (`island/config/aeaea.dat`).

```text
Aeaea
./data/island/aeaea_files
172.16.214.20 8051
2
--- ROUTES ---
Aeolia 172.16.214.21 8057
Ismarus 172.16.214.21 8058
Scheria 172.16.214.21 8059
```

El fitxer d'estoc (`island/data/Stock.db`) és un fitxer binari amb els registres
d'estoc que llegeix el procés Island.

### Ithaca

Ithaca utilitza dos fitxers dins de `./ithaca/config/`.

`ithaca.dat`:

```text
<nom d'Ithaca>
<directori dels objectes>
<IP d'Ithaca> <port d'Ithaca>
```

`voyages.dat`:

```text
<NomObjecte> <fitxer> <destinació> <recompensa>
...
```

## Compilació

Per compilar els projecte sencer cal executar `make`.

```bash
make
```

També es pot compilar un procés concret:

```bash
make Odysseus
make Island
make Ithaca
```

Ithaca enllaça `md5sum.o`, que calcula l'MD5 dels objectes mitjançant l'ordre
de sistema `md5sum`. Aquesta eina ha d'estar disponible al `PATH`.

Els executables `Odysseus`, `Island` i `Ithaca` es generen a l'arrel del projecte. Per eliminar els fitxers
generats:

```bash
make clean
```

Per executar un procés directament amb Valgrind:

```bash
make vPolyphemus
make vIthaca
make vIsland
```

## Execució

Cada procés s'ha d'executar en un terminal independent.

### Odysseus

```bash
./Odysseus config/odysseus/polyphemus.dat 
```

Arguments:

```text
Odysseus <config.dat>
```

### Island

```bash
./Island config/island/aeaea.dat <fitxer-stock.db>
```

Arguments:

```text
Island <config.dat> <stock.db>
```

### Ithaca

```bash
./Ithaca config/ithaca/ithaca.dat config/ithaca/voyages.dat
```

Arguments:

```text
Ithaca <config.dat> <voyages.dat>
```

## Comandes d'Odysseus

Les comandes són **case-insensitive**, no distingeixen entre majúscules i minúscules:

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

Per aturar qualsevol procés, premeu `Ctrl+C`.

## annex IPs
| server | ip
| ------ | --
| matagalls | `172.16.214.20`
| montserrat | `172.16.214.21`
| balandrau | `172.15.214.24`

**Ports**: ramon:`8050`-`8054`, ona:`8055-8059` (total:`8050-8059`)