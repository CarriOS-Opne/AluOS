#!/bin/sh
# AluOS 빌드 스크립트 (Linux / macOS) — clang + lld 필요
#   ./build.sh          BOOTX64.EFI 만들기
#   ./build.sh run      QEMU 로 실행 (qemu-system-x86_64, OVMF, mtools 필요 / 글꼴: kr.ttf 를 이 폴더에)
set -e
cd "$(dirname "$0")"

LLD_LINK=$(command -v lld-link || command -v lld-link-18 || command -v lld-link-17 || true)
[ -z "$LLD_LINK" ] && { echo "lld-link 를 찾지 못했습니다 (lld 를 설치하세요)"; exit 1; }

clang --target=x86_64-pc-win32-coff -ffreestanding -fno-stack-protector -fshort-wchar \
      -mno-red-zone -O2 -c bootx64.c -o bootx64.obj
"$LLD_LINK" -subsystem:efi_application -entry:EfiMain -nodefaultlib -out:BOOTX64.EFI bootx64.obj
rm -f bootx64.obj
echo "빌드 성공: $(pwd)/BOOTX64.EFI"

[ "$1" = "run" ] || exit 0

OVMF_CODE=""
for f in /usr/share/OVMF/OVMF_CODE_4M.fd /usr/share/OVMF/OVMF_CODE.fd /usr/share/edk2/x64/OVMF_CODE.fd \
         /usr/share/edk2-ovmf/x64/OVMF_CODE.fd /opt/homebrew/share/qemu/edk2-x86_64-code.fd /usr/local/share/qemu/edk2-x86_64-code.fd; do
    [ -f "$f" ] && { OVMF_CODE=$f; break; }
done
[ -z "$OVMF_CODE" ] && { echo "OVMF(UEFI 펌웨어)를 찾지 못했습니다"; exit 1; }

rm -f aluos.img
dd if=/dev/zero of=aluos.img bs=1M count=64 2>/dev/null
mformat -i aluos.img -F ::
mmd -i aluos.img ::/EFI ::/EFI/BOOT ::/EFI/CarriOS ::/EFI/CarriOS/Font
mcopy -i aluos.img BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
[ -f kr.ttf ] && mcopy -i aluos.img kr.ttf ::/EFI/CarriOS/Font/kr.ttf || echo "주의: kr.ttf 가 없어서 글자가 보이지 않습니다"
[ -f wallpaper.bmp ] && { mmd -i aluos.img ::/AluOS; mcopy -i aluos.img wallpaper.bmp ::/AluOS/wallpaper.bmp; }

qemu-system-x86_64 -machine q35 -m 1024 -vga std \
    -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
    -drive file=aluos.img,format=raw \
    -usb -device usb-tablet -device usb-kbd -net none
