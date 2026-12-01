#!/bin/bash

make clean
make
./main > image.ppm
feh image.ppm
