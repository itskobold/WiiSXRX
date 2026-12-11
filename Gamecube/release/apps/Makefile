#Creates a WiiSXRX Redistributable
ifndef ECHO
ECHO = echo
endif

VERSION = beta2.7

.PHONY:  all

all: dist

dist: ../WiiSXRX.dol clean
	@$(ECHO) "Making Redistributable..."
	@cp ../WiiSXRX.dol apps/WiiSXRX/boot.dol
	@mkdir -p \
		wiisxrx/bios \
		wiisxrx/saves \
		wiisxrx/savestates \
		ROMS/PS1
	@zip -r ../../WiiSXRX-$(VERSION).zip wiisxrx ROMS apps README
 
clean:
	@$(ECHO) "Cleaning..."
	@rm -f apps/WiiSXRX/boot.dol ../../WiiSXRX-*.zip