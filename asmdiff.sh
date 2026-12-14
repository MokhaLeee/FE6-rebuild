#!/bin/bash

OBJDUMP="$DEVKITARM/bin/arm-none-eabi-objdump -D -bbinary -marmv4t -Mforce-thumb"
OPTIONS="--start-address=$(($1)) --stop-address=$(($1 + $2))"
$OBJDUMP $OPTIONS roms/fe6.gba > base.dump
$OBJDUMP $OPTIONS fe6.gba > fe6.dump
diff -y base.dump fe6.dump
rm base.dump fe6.dump
