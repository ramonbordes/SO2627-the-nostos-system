# Sistemes Operatius 2026/27 - The Nostos System
### Autors
* Ona Brusi i Casadevall
* Ramon Bordes Margalet
---
## Configuració

### Odysseus
Els processos Odysseus tenen els fitxers de configuració al directori `config/odysseus/`. Exemple de format d'un fitxer `odysseus.dat`:
```
./data/odysseus/<carpeta_fitxers>
<Nom> <IP Ithaca> <PORT Ithaca>
<IP Aeaea> <PORT Aeaea>
<# diners>
<# aliments diferents>
<Aliment> <quantitat en kg>
...
```

### Island
Els processos Island tenen els fitxers de configuració al directori `config/island/`. Exemple de format d'un fitxer `island.dat`.
```
<Nom de la illa>
./data/island/<carpeta_fitxers>
<IP> <PORT>
<Capacitat del port>
--- ROUTES ---
<Nom illa> <IP illa> <PORT illa>
...
```

### Ithaca
El procés Ithaca té 2 fitxers de configuració ubicats al directori `config/ithaca/`.
* Fitxer `ithaca.dat`:
```
<Nom (Ithaca)>
<path_directori_objectes>
<IP Ithaca> <PORT Ithaca>
```
* Fitxer `voyages.dat`:
```
<OBJECT> <FILE> <DESTINATION> <REWARD>
...
```

## Compilació

Cal executar
```bash
make [Odysseus|Island|Ithaca]
```

## Execució dels processos

### Odysseus
```
./Odysseus config/odysseus/config.dat
```
### Island
```
./Island config/island/config.dat data/island/stock.db
```
### Ithaca
```
./Ithaca config/ithaca/ithaca.dat config/ithaca/voyages.dat
``` 