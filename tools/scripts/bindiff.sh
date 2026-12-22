#!/bin/sh

TAR=fe6

xxd $TAR.gba > $TAR.hex
xxd roms/fe6.gba > base.hex
diff $TAR.hex base.hex
rm $TAR.hex base.hex
