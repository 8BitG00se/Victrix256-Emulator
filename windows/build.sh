#!/bin/bash
# Victrix256 Emulator - Windows build (MSYS2 MinGW64).   (c) 2026 Mong00se
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
echo "== packages"
pacman -Sy || true
for p in autotools base-devel unzip zip p7zip flex bison git dos2unix texinfo libiconv gettext; do pacman -S --noconfirm --needed $p || echo "WARN: $p failed"; done
for p in libiconv gettext curl gcc glew gtk3 ntldd flac giflib lame libvorbis mpg123 portaudio pkgconf make; do
  pacman -S --noconfirm --needed mingw-w64-x86_64-$p || echo "WARN: mingw-w64-x86_64-$p failed"
done
# optional: icon tools and xa (the build still works without them, only the icon / test programs are skipped)
for p in icoutils xa65 xa; do pacman -S --noconfirm --needed mingw-w64-x86_64-$p || pacman -S --noconfirm --needed $p || echo "NOTE: $p not available - skipping"; done
# xa assembler: not in MSYS2 repos, so build it from source (needed for psiddrv)
if ! command -v xa >/dev/null 2>&1 && ! command -v xa65 >/dev/null 2>&1; then
  echo "== building xa from source"
  XD="$HOME/xa-build"; rm -rf "$XD"; mkdir -p "$XD"; cd "$XD"
  ( curl -fsSL -m 120 -o xa.tgz https://www.floodgap.com/retrotech/xa/dists/xa-2.4.1.tar.gz && tar xzf xa.tgz && mv xa-2.4.1 xa65 ) \
   || git clone --depth 1 https://github.com/fachat/xa65.git xa65 \
   || echo "WARN: could not fetch xa source"
  if [ -d xa65 ]; then
    cd xa65; make CC=gcc || make CC=gcc xa || true
    BIN=$(find . -name "xa.exe" -o -name xa -type f | head -1)
    mkdir -p "$HOME/bin"; cp "$BIN" "$HOME/bin/xa.exe" && echo "xa built OK"
  fi
  cd "$HERE"
fi
export PATH="$HOME/bin:$PATH"
# iconv: configure only checks it exists (nothing in the build uses it)
if ! command -v iconv >/dev/null 2>&1; then
  echo "== iconv missing, trying packages"
  pacman -Fy >/dev/null 2>&1 || true
  pacman -S --noconfirm --needed libiconv-devel >/dev/null 2>&1 || true
  pacman -S --noconfirm --needed mingw-w64-x86_64-libiconv >/dev/null 2>&1 || true
  if ! command -v iconv >/dev/null 2>&1; then
    echo "NOTE: no iconv tool in MSYS2, using a pass-through stand-in (not used by the build)"
    mkdir -p "$HOME/bin"; printf '#!/bin/sh\ncat\n' > "$HOME/bin/iconv"; chmod +x "$HOME/bin/iconv"
  fi
fi
export PATH="$HOME/bin:$PATH"
# icotool: icoutils is not in MSYS2 here, so compile a small stand-in (PNG -> .ico)
if ! command -v icotool >/dev/null 2>&1; then
  echo "== building icotool stand-in"
  mkdir -p "$HOME/bin" "$HOME/ico-build"
  cat > "$HOME/ico-build/icotool.c" <<'ICOEOF'
/* minimal icotool stand-in: icotool -c -o out.ico a.png b.png ...  (c) 2026 Mong00se */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void w16(FILE*f,unsigned v){fputc(v&255,f);fputc(v>>8&255,f);}
static void w32(FILE*f,unsigned long v){w16(f,v&65535);w16(f,v>>16&65535);}
int main(int argc,char**argv){
  const char*out=NULL; int n=0,i; char*files[256];
  for(i=1;i<argc;i++){
    if(!strcmp(argv[i],"-o")&&i+1<argc){out=argv[++i];}
    else if(argv[i][0]=='-') continue;
    else if(n<256) files[n++]=argv[i];
  }
  if(!out||!n){fprintf(stderr,"usage: icotool -c -o out.ico in.png...\n");return 1;}
  unsigned char*d[256]; long sz[256]; int wd[256],ht[256];
  for(i=0;i<n;i++){
    FILE*f=fopen(files[i],"rb"); if(!f){perror(files[i]);return 1;}
    fseek(f,0,SEEK_END); sz[i]=ftell(f); fseek(f,0,SEEK_SET);
    d[i]=malloc(sz[i]); if(fread(d[i],1,sz[i],f)!=(size_t)sz[i]){return 1;} fclose(f);
    if(sz[i]<24||memcmp(d[i]+1,"PNG",3)){fprintf(stderr,"%s: not PNG\n",files[i]);return 1;}
    wd[i]=d[i][18]<<8|d[i][19]; ht[i]=d[i][22]<<8|d[i][23];
  }
  FILE*o=fopen(out,"wb"); if(!o){perror(out);return 1;}
  w16(o,0);w16(o,1);w16(o,n);
  unsigned long off=6+16*n;
  for(i=0;i<n;i++){
    fputc(wd[i]>=256?0:wd[i],o);fputc(ht[i]>=256?0:ht[i],o);fputc(0,o);fputc(0,o);
    w16(o,1);w16(o,32);w32(o,sz[i]);w32(o,off);off+=sz[i];
  }
  for(i=0;i<n;i++) fwrite(d[i],1,sz[i],o);
  fclose(o); return 0;}
ICOEOF
  gcc -O2 -o "$HOME/bin/icotool.exe" "$HOME/ico-build/icotool.c" && echo "icotool built OK" || echo "WARN: icotool build failed"
fi
export PATH="$HOME/bin:$PATH"
echo "== tools check"; which gcc make autoconf automake pkg-config || true; pkg-config --modversion gtk+-3.0 || { echo "GTK3 dev files missing - stop"; exit 1; }
echo "== source"
W="$HOME/victrix-build"; rm -rf "$W"; mkdir -p "$W/src" "$W/obj"
unzip -q "$HERE/source/victrix256-emulator-src-3.zip" -d "$W/src"
cd "$W/src"; export OSTYPE=MSYS
echo "== autogen"; ./autogen.sh
cd "$W/obj"
echo "== configure"; ../src/configure --enable-gtk3ui --disable-pdf-docs --disable-arch
echo "== make"
if ! make -k -j4 > "$HERE/make-log.txt" 2>&1; then
  echo "== MAKE FAILED - first errors:"
  grep -n -B3 -A8 "error:\|undefined reference\|No such file\|\*\*\*" "$HERE/make-log.txt" | grep -v "warning" | head -70
  echo "== retry single job"
  make -j1 2>&1 | grep -v "^\(  *[0-9]* |\|.*warning\|.*note:\)" | tail -40
  exit 1
fi
tail -3 "$HERE/make-log.txt"
echo "== bindist"; make bindist
echo "== collect"
rm -rf "$HERE/build-out/"*; cp -r "$W/obj"/*win64* "$HERE/build-out/" 2>/dev/null || true
find "$W/obj" -maxdepth 2 \( -name "*.7z" -o -name "*.zip" \) -exec cp {} "$HERE/build-out/" \;
ls -la "$HERE/build-out"
echo "== BUILD DONE"
