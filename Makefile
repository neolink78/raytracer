PRESET ?= unix-debug
SCENE ?= scenes/demo.json

.PHONY: build run worker test clean

build:
	cmake --preset $(PRESET)
	cmake --build --preset $(PRESET)

run: build
	./build/$(PRESET)/raytracer $(SCENE)

# Starts a worker of the farm (ADR 0026): make worker CONTROLLER=host:port GROUP=name LOGIN=login
worker: build
	./build/$(PRESET)/worker $(CONTROLLER) $(GROUP) $(LOGIN)

test: build
	ctest --preset $(PRESET)

clean:
	rm -rf build/$(PRESET)
