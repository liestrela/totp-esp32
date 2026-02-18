.PHONY: build flash monitor config clean

all: build

build:
	idf.py build

flash: build
	idf.py flash

monitor: flash
	idf.py monitor

config:
	idf.py menuconfig

clean:
	idf.py fullclean
