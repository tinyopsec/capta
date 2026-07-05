PREFIX  = /usr/local
DESTDIR =

CC      = cc
BIN     = capta
OBJ     = capta.o imlib.o

INCS    = -I/usr/include
LIBS    = -lImlib2 -lX11

CFLAGS  = -std=c99 -pedantic -Wall -Wextra -Werror $(INCS)
LDFLAGS = $(LIBS)

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) -o $@

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(BIN)

install: all
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(BIN) $(DESTDIR)$(PREFIX)/bin/$(BIN)

.PHONY: all clean install
