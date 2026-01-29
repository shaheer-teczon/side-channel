#!/bin/bash

FILES="attacker* victim* Makefile "

if [ -e libmd.so ]; then
  FILES+=libmd.so
fi

rsync -av $FILES scad:
