#!/bin/sh
# teyp/prog ve teyp/guncelle.xz dosyalarini kaynaktan yeniden uretir. Gerekenler: go, xz, "pip install ziglang"
set -e; cd "$(dirname "$0")"
python3 -m ziglang cc -target arm-linux-musleabi -mcpu=cortex_a7 -O2 -static -s -w ../harita/prog.c -o ../teyp/prog -lm
(cd guncelle && CGO_ENABLED=0 GOOS=linux GOARCH=arm GOARM=7 go build -trimpath -ldflags "-s -w" -o /tmp/guncelle .)
xz -9e -c /tmp/guncelle > ../teyp/guncelle.xz; rm /tmp/guncelle; ls -l ../teyp
