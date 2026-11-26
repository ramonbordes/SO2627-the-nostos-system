# The Nostos System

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
│   ├── ithaca/       Implementació i utilitats d'Ithaca
│   ├── lib/          Llibreries i objectes auxiliars
│   └── odysseus/     Implementació del procés Odysseus
├── Makefile
└── README.md
```

## Requisits

- Linux o un altre sistema amb eines POSIX.
- `gcc`, `make` i `md5sum`.
- Valgrind és opcional i només cal per a la comprovació de memòria.
- Les direccions IP i els ports dels fitxers de configuració han de ser
  accessibles des dels equips que executaran els processos.

## Distribució dels processos

| Procés | Fitxer de configuració | Fitxers de dades | Exemple |
| --- | --- | --- | --- |
| Odysseus | `config/odysseus/<vaixell>.dat` | `files_path` indicat dins la configuració | `./Odysseus config/odysseus/polyphemus.dat` |
| Island | `config/island/<illa>.dat` | Fitxer binari d'estoc passat com a segon argument | `./Island config/island/aeaea.dat <stock.db>` |
| Ithaca | `config/ithaca/ithaca.dat` i `config/ithaca/voyages.dat` | Objectes indicats a `voyages.dat` i directoris creats per Ithaca | `./Ithaca config/ithaca/ithaca.dat config/ithaca/voyages.dat` |

Cada procés s'executa en un terminal independent i a la màquina que tingui
l'adreça configurada per a aquest procés. L'IP i el port de cada component
són autoritats a partir dels fitxers de `config/`; els processos han de poder
connectar-se entre les màquines per aquests ports.

## Configuració

### Odysseus

Els fitxers de configuració d'Odysseus es troben a
`config/odysseus/`. El format és:

```text
<path on guardarà fixters>
<Nom> <IP Ithaca> <PORT Ithaca>
<IP Aeaea> <PORT Aeaea>
<# diners>
<# d'aliments diferents>
<NOM aliment> <QUANTITAT aliment>
...
```

Exemple d'un fitxer `config/odysseus/polyphemus.dat`:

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
172.16.214.20 8051
2
--- ROUTES ---
Aeolia 172.16.214.21 8057
Ismarus 172.16.214.21 8058
Scheria 172.16.214.21 8059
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