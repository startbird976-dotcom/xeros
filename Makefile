PREFIX ?= /usr/local
CC ?= cc
CXX ?= c++
GO ?= go
BUILD := build

.PHONY: all clean install uninstall test
all: $(BUILD)/xeros-core $(BUILD)/xeros

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/lexer.o: core/lexer.c core/lexer.h | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Wpedantic -fstack-protector-strong -D_FORTIFY_SOURCE=2 -c core/lexer.c -o $@

$(BUILD)/xeros-core: runtime/main.cpp $(BUILD)/lexer.o
	$(CXX) -std=c++17 -O2 -Wall -Wextra -Wpedantic -fstack-protector-strong runtime/main.cpp $(BUILD)/lexer.o -o $@

$(BUILD)/xeros: cli/main.go | $(BUILD)
	cd cli && $(GO) build -trimpath -o ../$(BUILD)/xeros .

install: all
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 0755 $(BUILD)/xeros $(DESTDIR)$(PREFIX)/bin/xeros
	install -m 0755 $(BUILD)/xeros-core $(DESTDIR)$(PREFIX)/bin/xeros-core

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/xeros $(DESTDIR)$(PREFIX)/bin/xeros-core

test: all
	$(BUILD)/xeros tests/hello.xrs
	$(BUILD)/xeros tests/variables.xrs
	$(BUILD)/xeros tests/math.xrs
	$(BUILD)/xeros tests/variable_math.xrs
	$(BUILD)/xeros tests/stdlib.xrs
	bash tests/security.sh $(BUILD)/xeros
	bash tests/cli.sh $(BUILD)/xeros
	bash tests/check-mode.sh $(BUILD)/xeros

clean:
	rm -rf $(BUILD)
