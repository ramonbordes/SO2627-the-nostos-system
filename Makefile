all: clean Odysseus Ithaca Island


### Executables ###

Odysseus: src/obj/Odysseus.o src/obj/utils.o
	gcc src/obj/Odysseus.o  src/obj/utils.o -o Odysseus -g -Wall -Wextra

Ithaca: src/obj/Ithaca.o src/obj/utils.o
	gcc src/obj/Ithaca.o src/obj/utils.o -o Ithaca -g -Wall -Wextra

Island: src/obj/Island.o src/obj/utils.o src/lib/sphragis.o
	gcc src/obj/Island.o src/obj/utils.o src/lib/sphragis.o -o Island -g -Wall -Wextra

### Valgrind ###

valgrind-Odysseus: Odysseus
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Odysseus config/odysseus/polyphemus.dat

valgrind-Ithaca: Ithaca
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Ithaca config/ithaca/ithaca.dat config/ithaca/voyages.dat

valgrind-Island: Island
	valgrind --leak-check=full --track-origins=yes --show-leak-kinds=all ./Island config/island/aeaea.dat data/island/Aeaea.db

### Object files ###

src/obj/Odysseus.o: src/odysseus/Odysseus.c src/common/utils.h
	gcc src/odysseus/Odysseus.c -c -o src/obj/Odysseus.o -g -Wall -Wextra

src/obj/Ithaca.o: src/ithaca/Ithaca.c src/common/utils.h src/lib/sphragis.h
	gcc src/ithaca/Ithaca.c -c -o src/obj/Ithaca.o -g -Wall -Wextra

src/obj/Island.o: src/island/Island.c src/common/utils.h
	gcc src/island/Island.c -c -o src/obj/Island.o -g -Wall -Wextra

src/obj/utils.o: src/common/utils.c src/common/utils.h
	gcc src/common/utils.c -c -o src/obj/utils.o -g -Wall -Wextra

### clean ###

clean:
	rm -f src/obj/*.o
	rm -f Odysseus
	rm -f Ithaca
	rm -f Island