VALGRIND_FLAGS = --leak-check=full --track-origins=yes
ISLAND_STOCK ?= data/island/stock.db

all: clean Odysseus Ithaca Island

.PHONY: all clean valgrind-Odysseus valgrind-Ithaca valgrind-Island

### Executables ###

Odysseus: src/obj/Odysseus.o src/obj/utils.o
	gcc src/obj/Odysseus.o  src/obj/utils.o -o Odysseus -g -Wall -Wextra

Ithaca: src/obj/Ithaca.o src/obj/utils.o
	gcc src/obj/Ithaca.o src/obj/utils.o -o Ithaca -g -Wall -Wextra

Island: src/obj/Island.o src/obj/utils.o src/lib/sphragis.o
	gcc src/obj/Island.o src/obj/utils.o src/lib/sphragis.o -o Island -g -Wall -Wextra

### Valgrind ###

valgrind-Odysseus: Odysseus
	valgrind $(VALGRIND_FLAGS) ./Odysseus config/odysseus/polyphemus.dat

valgrind-Ithaca: Ithaca
	valgrind $(VALGRIND_FLAGS) ./Ithaca config/ithaca/ithaca.dat config/ithaca/voyages.dat

valgrind-Island: Island
	valgrind $(VALGRIND_FLAGS) ./Island config/island/aeaea.dat $(ISLAND_STOCK)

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