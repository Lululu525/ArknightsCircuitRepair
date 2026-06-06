#!/bin/bash
cd "$(dirname "$0")"
if [ ! -f dist/ArknightsCircuitRepair_Linux ]; then
  make
fi
./dist/ArknightsCircuitRepair_Linux 8080
