all: dirs odysseus/Odysseus ithaca/Ithaca island/Island

odysseus/Odysseus: src/obj/Odysseus.o src/lib/sphragis.o src/obj/utils.o src/obj/communication.o src/obj/terminal.o src/obj/navigation.o src/obj/market.o src/obj/transfer.o src/obj/stock.o src/obj/voyage.o
	gcc src/obj/Odysseus.o src/lib/sphragis.o src/obj/utils.o src/obj/communication.o src/obj/terminal.o src/obj/navigation.o src/obj/market.o src/obj/transfer.o src/obj/stock.o src/obj/voyage.o -o odysseus/Odysseus -g -Wall -Wextra

island/Island: src/obj/Island.o src/obj/transfer.o src/obj/utils.o src/obj/communication.o src/obj/fifo.o src/lib/sphragis.o
	gcc src/obj/Island.o src/obj/transfer.o src/obj/utils.o src/obj/communication.o src/obj/fifo.o src/lib/sphragis.o -o island/Island -g -Wall -Wextra -lpthread

ithaca/Ithaca: src/obj/Ithaca.o src/obj/transfer.o src/obj/utils.o src/obj/communication.o src/lib/sphragis.o
	gcc src/obj/Ithaca.o src/obj/transfer.o src/obj/utils.o src/obj/communication.o src/lib/sphragis.o -o ithaca/Ithaca -g -Wall -Wextra -lpthread
  
### build ###
src/obj/Ithaca.o: src/ithaca/Ithaca.c src/common/utils.h src/common/communication.h src/common/transfer.h src/lib/sphragis.h
	mkdir -p src/obj/ && gcc src/ithaca/Ithaca.c -c -o src/obj/Ithaca.o -g -Wall -Wextra -lpthread

src/obj/Odysseus.o: src/odysseus/Odysseus.c src/lib/sphragis.h src/common/utils.h src/common/communication.h src/odysseus/terminal.h src/odysseus/navigation.h src/odysseus/market.h src/common/transfer.h src/odysseus/stock.h src/odysseus/voyage.h
	mkdir -p src/obj/ && gcc src/odysseus/Odysseus.c -c -o src/obj/Odysseus.o -g -Wall -Wextra

src/obj/Island.o: src/island/Island.c src/common/utils.h src/common/communication.h src/common/fifo.h src/common/transfer.h src/lib/sphragis.h
	mkdir -p src/obj/ && gcc src/island/Island.c -c -o src/obj/Island.o -g -Wall -Wextra -lpthread
  
src/obj/transfer.o: src/common/transfer.c src/common/transfer.h src/common/communication.h src/common/utils.h
	mkdir -p src/obj/ && gcc src/common/transfer.c -c -o src/obj/transfer.o -g -Wall -Wextra
  
src/obj/terminal.o: src/odysseus/terminal.c src/odysseus/terminal.h src/common/utils.h
	mkdir -p src/obj/ && gcc src/odysseus/terminal.c -c -o src/obj/terminal.o -g -Wall -Wextra

src/obj/utils.o: src/common/utils.c src/common/utils.h
	mkdir -p src/obj/ && gcc src/common/utils.c -c -o src/obj/utils.o -g -Wall -Wextra

src/obj/communication.o: src/common/communication.c src/common/communication.h
	mkdir -p src/obj/ && gcc src/common/communication.c -c -o src/obj/communication.o -g -Wall -Wextra

src/obj/fifo.o: src/common/fifo.c src/common/fifo.h
	mkdir -p src/obj/ && gcc src/common/fifo.c -c -o src/obj/fifo.o -g -Wall -Wextra

src/obj/navigation.o: src/odysseus/navigation.c src/odysseus/navigation.h src/lib/sphragis.h
	mkdir -p src/obj/ && gcc src/odysseus/navigation.c -c -o src/obj/navigation.o  -g -Wall -Wextra

src/obj/market.o: src/odysseus/market.c src/odysseus/market.h
	mkdir -p src/obj/ && gcc src/odysseus/market.c -c -o src/obj/market.o -g -Wall -Wextra

src/obj/stock.o: src/odysseus/stock.c src/odysseus/stock.h
	mkdir -p src/obj/ && gcc src/odysseus/stock.c -c -o src/obj/stock.o -g -Wall -Wextra

src/obj/voyage.o: src/odysseus/voyage.c src/odysseus/voyage.h
	mkdir -p src/obj/ && gcc src/odysseus/voyage.c -c -o src/obj/voyage.o -g -Wall -Wextra


### Ithaca ###
vIthaca: ithaca/Ithaca
	cd ithaca/ && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Ithaca config/ithaca.dat config/voyages.dat

### processos Odysseus ###
vPolyphemus: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/polyphemus_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus config/polyphemus.dat

vTelemachus: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/telemachus_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus config/telemachus.dat

vPenelope: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/penelope_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus config/penelope.dat

vEumaeus: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/eumaeus_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus config/eumaeus.dat

### processos Island ###
vAeaea: island/Island
	cd island/ && mkdir -p data/aeaea_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/aeaea.dat data/Aeaea.db

vAeolia: island/Island
	cd island/ && mkdir -p data/aeolia_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/aeolia.dat data/Aeolia.db

vIsmarus: island/Island
	cd island/ && mkdir -p data/ismarus_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/ismarus.dat data/Ismarus.db

vOgygia: island/Island
	cd island/ && mkdir -p data/ogygia_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/ogygia.dat data/Ogygia.db

vScheria: island/Island
	cd island/ && mkdir -p data/scheria_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/scheria.dat data/Scheria.db

vThrinacia: island/Island
	cd island/ && mkdir -p data/thrinacia_files && valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/thrinacia.dat data/Thrinacia.db

########## per fer proves sense valgrind ###############

### Ithaca ###
Ithaca: ithaca/Ithaca
	cd ithaca/ && ./Ithaca config/ithaca.dat config/voyages.dat

### processos Odysseus ###
Polyphemus: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/polyphemus_files && ./Odysseus config/polyphemus.dat

Telemachus: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/telemachus_files && ./Odysseus config/telemachus.dat

Penelope: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/penelope_files && ./Odysseus config/penelope.dat

Eumaeus: odysseus/Odysseus
	cd odysseus/ && mkdir -p data/eumaeus_files && ./Odysseus config/eumaeus.dat

### processos Island ###
Aeaea: island/Island
	cd island/ && mkdir -p data/aeaea_files && ./Island config/aeaea.dat data/Aeaea.db

Aeolia: island/Island
	cd island/ && mkdir -p data/aeolia_files && ./Island config/aeolia.dat data/Aeolia.db

Ismarus: island/Island
	cd island/ && mkdir -p data/ismarus_files && ./Island config/ismarus.dat data/Ismarus.db

Ogygia: island/Island
	cd island/ && mkdir -p data/ogygia_files && ./Island config/ogygia.dat data/Ogygia.db

Scheria: island/Island
	cd island/ && mkdir -p data/scheria_files && ./Island config/scheria.dat data/Scheria.db

Thrinacia: island/Island
	cd island/ && mkdir -p data/thrinacia_files && ./Island config/thrinacia.dat data/Thrinacia.db


### crear directoris imprescindibles ###
dirs:
	mkdir -p src/obj/
	mkdir -p odysseus/data && cd odysseus/data && mkdir -p eumaeus_files penelope_files polyphemus_files telemachus_files
	mkdir -p island/data && cd island/data && mkdir -p aeaea_files aeolia_files ismarus_files ogygia_files scheria_files thrinacia_files
	mkdir -p ithaca/objects

### cleans ###
cleanO:
	rm -f src/obj/*.o

clean:
	rm -f src/obj/*.o
	rm -f odysseus/Odysseus
	rm -f ithaca/Ithaca
	rm -f island/Island

# Afegit per facilitar la sincronitzacio VSCode --> matagalls/montserrat
deep-clean-src: clean
	rm -rf src/common/
	rm -rf src/island/
	rm -rf src/ithaca/
	rm -rf src/odysseus/