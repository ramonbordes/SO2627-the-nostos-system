"# The Nostos System

Projecte de Sistemes Operatius del curs 2026/27. El sistema modela el viatge
d'Ulisses mitjançant tres tipus de processos:

- **Odysseus**: procés interactiu que representa el vaixell i permet introduir
  ordres.
- **Island**: procés que representa una illa, el seu estoc i les rutes
  disponibles.
- **Ithaca**: procés que gestiona els viatges i les recompenses disponibles.

## Autors

- Ona Brusi i Casadevall
- Ramon Bordes Margalet

## Requisits

- Sistema operatiu compatible amb POSIX.
- `gcc`.
- `make`.

Les ordres següents s'han d'executar des de l'arrel del repositori, ja que les
configuracions contenen rutes relatives.

## Estructura del projecte

```text
.
├── config/
│   ├── island/       Configuració de les illes
│   ├── ithaca/       Configuració d'Ithaca i dels viatges
│   └── odysseus/     Configuració dels vaixells
├── src/
│   ├── common/       Funcions comunes
│   ├── island/       Implementació del procés Island
│   ├── ithaca/       Implementació del procés Ithaca
│   ├── lib/          Llibreries i objectes auxiliars
│   └── odysseus/     Implementació del procés Odysseus
├── Makefile
└── README.md
```

## Configuració

### Odysseus

Els fitxers de configuració d'Odysseus es troben a
`config/odysseus/`. El format és:

```text
<directori dels fitxers del vaixell>
<nom> <IP d'Ithaca> <port d'Ithaca>
<IP d'Aeaea> <port d'Aeaea>
<diners inicials>
<nombre de productes>
<producte> <quantitat en kg>
...
```
///TODO: mirar que estigui be
Exemple (`config/odysseus/polyphemus.dat`):

```text
./data/odysseus/polyphemus_files
Polyphemus 172.16.214.18 9001
172.16.214.20 9002
250
2
Barley 40
DriedFigs 60
```

### Island

Els fitxers de configuració de les illes es troben a `config/island/`. El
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

Exemple (`config/island/aeaea.dat`):

```text
Aeaea
./data/island/aeaea_files
172.16.214.20 9002
2
--- ROUTES ---
Aeolia 172.16.214.18 9003
Ismarus 172.16.214.21 9004
Scheria 172.16.214.20 9005
```

El fitxer d'estoc (`stock.db`) és un fitxer binari amb els registres
d'estoc que llegeix el procés Island.

### Ithaca

Ithaca utilitza dos fitxers dins de `config/ithaca/`.

`ithaca.dat`:

```text
<nom d'Ithaca>
<directori dels objectes>
<IP d'Ithaca> <port d'Ithaca>
```

`voyages.dat`:

```text
<objecte> <fitxer> <destinació> <recompensa>
...
```

Exemple:

```text
AeolusBagOfWinds objects/aeolus_bag_of_winds.png Scheria 1150
```

## Compilació

Per compilar els tres executables:

```bash
make
```

També es pot compilar un procés concret:

```bash
make Odysseus
make Island
make Ithaca
```

Els executables es generen a l'arrel del projecte. Per eliminar els fitxers
generats:

```bash
make clean
```

Per executar un procés directament amb Valgrind:

```bash
make valgrind-Odysseus
make valgrind-Ithaca
make valgrind-Island
```

La regla d'Island assumeix que l'estoc és
`data/island/stock.db`. Es pot indicar un altre fitxer així:

```bash
make valgrind-Island ISLAND_STOCK=./ruta/al/stock.db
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

## Ordres d'Odysseus

Les ordres no distingeixen entre majúscules i minúscules:

| Ordre | Descripció |
| --- | --- |
| `CONNECT ITHACA` | Connecta amb Ithaca. |
| `LIST VOYAGES` | Mostra els viatges disponibles. |
| `ACCEPT <id>` | Accepta un viatge pel seu identificador. |
| `SAIL <illa>` | Navega cap a una illa. |
| `MAP` | Mostra el mapa de rutes. |
| `LIST MARKET` | Mostra el mercat de l'illa actual. |
| `BUY <producte> <quantitat>` | Compra una quantitat de producte. |
| `SELL <producte> <quantitat>` | Ven una quantitat de producte. |
| `STATUS` | Mostra l'estat actual d'Odysseus. |
| `DELILVER` | Intenta lliurar l'objecte del viatge. |
| `CLAIM` | Reclama la recompensa del viatge. |

Per aturar qualsevol procés, premeu `Ctrl+C`.
"

## Annex: IPs
| host | @IP |
| ---- | --- |
| `matagalls.salle.url.edu`   | `172.16.214.20`
| `montserrat.salle.url.edu`  | `172.16.214.21`
| `balandrau.salle.url.edu`   | `172.16.214.24`