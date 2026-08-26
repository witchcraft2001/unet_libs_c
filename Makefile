.PHONY: all build netinfo ping clean

all: build

build:
	solidc/tools/build.sh all

netinfo:
	solidc/tools/build.sh netinfo

ping:
	solidc/tools/build.sh ping

clean:
	rm -rf solidc/build
