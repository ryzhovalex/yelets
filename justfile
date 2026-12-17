set shell := ["nu", "-c"]

target_name := "yelets"

default: run

build:
	scons mode=raw

run: build
	./bin/{{target_name}} examples/start.y




