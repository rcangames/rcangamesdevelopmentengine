#!/usr/bin/env bash
# RGDE - RCAN Games Development Engine
# Motor-bagimsiz cekirdegi derler ve testleri calistirir.
#
# Cikti: Build/Native/Linux/libRGDE_CORE.a  (RCANCore modulu tarafindan linklenir)
set -euo pipefail

cd "$(dirname "$0")/.."

echo "[1/3] Cekirdek kutuphane + testler + CLI derleniyor..."
make -j"$(nproc)"

echo "[2/3] Testler calistiriliyor..."
make test

echo "[3/3] Cikti: Build/Native/Linux/libRGDE_CORE.a"
ls -l Build/Native/Linux/libRGDE_CORE.a
