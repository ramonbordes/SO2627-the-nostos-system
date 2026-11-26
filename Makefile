all: Odysseus Ithaca Island

Odysseus: src/obj/Odysseus.o src/lib/sphragis.o src/obj/utils.o src/obj/communication.o src/obj/terminal.o src/obj/navigation.o src/obj/market.o
	gcc src/obj/Odysseus.o src/lib/sphragis.o src/obj/utils.o src/obj/communication.o src/obj/terminal.o src/obj/navigation.o src/obj/market.o -o Odysseus -g -Wall -Wextra

Island: src/obj/Island.o src/obj/transfer.o src/obj/md5sum.o src/obj/utils.o src/obj/communication.o src/obj/fifo.o src/lib/sphragis.o
	gcc src/obj/Island.o src/obj/transfer.o src/obj/md5sum.o src/obj/utils.o src/obj/communication.o src/obj/fifo.o src/lib/sphragis.o -o Island -g -Wall -Wextra

Ithaca: src/obj/Ithaca.o src/obj/transfer.o src/obj/md5sum.o src/obj/utils.o src/obj/communication.o src/lib/sphragis.o
	gcc src/obj/Ithaca.o src/obj/transfer.o src/obj/md5sum.o src/obj/utils.o src/obj/communication.o src/lib/sphragis.o -o Ithaca -g -Wall -Wextra
  

src/obj/Ithaca.o: src/ithaca/Ithaca.c src/common/utils.h src/common/communication.h src/common/transfer.h src/lib/sphragis.h
	gcc src/ithaca/Ithaca.c -c -o src/obj/Ithaca.o -g -Wall -Wextra

src/obj/Odysseus.o: src/odysseus/Odysseus.c src/lib/sphragis.h src/common/utils.h src/common/communication.h src/odysseus/terminal.h src/odysseus/navigation.h src/odysseus/market.h
	mkdir -p src/obj/
	gcc src/odysseus/Odysseus.c -c -o src/obj/Odysseus.o -g -Wall -Wextra

src/obj/Island.o: src/island/Island.c src/common/utils.h src/common/communication.h src/common/fifo.h src/common/transfer.h src/lib/sphragis.h
	gcc src/island/Island.c -c -o src/obj/Island.o -g -Wall -Wextra
  
src/obj/transfer.o: src/common/transfer.c src/common/transfer.h src/common/md5sum.h src/common/communication.h src/common/utils.h
	gcc src/common/transfer.c -c -o src/obj/transfer.o -g -Wall -Wextra
  
src/obj/terminal.o: src/odysseus/terminal.c src/odysseus/terminal.h src/common/utils.h
	mkdir -p src/obj/
	gcc src/odysseus/terminal.c -c -o src/obj/terminal.o -g -Wall -Wextra

src/obj/md5sum.o: src/common/md5sum.c src/common/md5sum.h
	gcc src/common/md5sum.c -c -o src/obj/md5sum.o -g -Wall -Wextra

src/obj/utils.o: src/common/utils.c src/common/utils.h
	mkdir -p src/obj/
	gcc src/common/utils.c -c -o src/obj/utils.o -g -Wall -Wextra

src/obj/communication.o: src/common/communication.c src/common/communication.h
	mkdir -p src/obj/
	gcc src/common/communication.c -c -o src/obj/communication.o -g -Wall -Wextra

src/obj/fifo.o: src/common/fifo.c src/common/fifo.h
	mkdir -p src/obj/
	gcc src/common/fifo.c -c -o src/obj/fifo.o -g -Wall -Wextra

src/obj/navigation.o: src/odysseus/navigation.c src/odysseus/navigation.h src/lib/sphragis.h
	mkdir -p src/obj/
	gcc src/odysseus/navigation.c -c -o src/obj/navigation.o  -g -Wall -Wextra

src/obj/market.o: src/odysseus/market.c src/odysseus/market.h
	mkdir -p src/obj/
	gcc src/odysseus/market.c -c -o src/obj/market.o -g -Wall -Wextra


vIthaca: Ithaca
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Ithaca data/ithaca/ithaca.dat data/ithaca/voyages.dat

vPolyphemus: Odysseus
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus data/odysseus/polyphemus.dat

vTelemachus: Odysseus
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus data/odysseus/telemachus.dat

vAeaea: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island data/island/aeaea.dat data/island/Aeaea.db

vAeolia: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island data/island/aeolia.dat data/island/Aeolia.db

vIsmarus: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island data/island/ismarus.dat data/island/Ismarus.db

vOgygia: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island data/island/ogygia.dat data/island/Ogygia.db

vScheria: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island data/island/scheria.dat data/island/Scheria.db

vThrinacia: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island data/island/thrinacia.dat data/island/Thrinacia.db

vScheria: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/island/scheria.dat data/island/Scheria.db

vThrinacia: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/island/thrinacia.dat data/island/Thrinacia.db
	

cleanO:
	rm -f src/obj/*.o

clean:
	rm -f src/obj/*.o
	rm -f Odysseus
	rm -f Ithaca
	rm -f Island

# Afegit per facilitar la sincronitzacio VSCode --> matagalls/montserrat
deep-clean-src: clean
	rm -rf src/common/
	rm -rf src/island/
	rm -rf src/ithaca/
	rm -rf src/odysseus/