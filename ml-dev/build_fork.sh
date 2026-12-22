#!/usr/bin/env bash
# Build the film-mode ML fork inside WSL (or any Linux) and collect the card
# files (autoexec.bin + ML/ folder, ready to copy to the card).
#
#   build_fork.sh                 EOS M          -> ml-dev/out/fork/
#   build_fork.sh 650D.104        another camera -> ml-dev/out/fork-650D.104/
#
# The film OS is a module on every camera (ML/modules/filmos.mo, loaded after
# boot): autoexec.bin keeps only Magic Lantern and three hooks, so it takes
# about as much of the camera's memory at power on as Magic Lantern alone
# (MEMORY.md). For trying things, not for release:
#   build_fork.sh 6D.116 --built-in
#                                 the film OS inside autoexec.bin, as every camera had it until 0.1.2 and
#                                 some until 0.1.6: ~210 KB more at boot, more than most cameras can give
#                                 -> ml-dev/out/fork-6D.116-builtin/
#   build_fork.sh EOSM.202 --core
#                                 M-Film Core: Magic Lantern cut down to what M-Film uses (apply_fork.py
#                                 CORE_FEATURES) and the film OS built in, no ML modules on the card
#                                 -> ml-dev/out/fork-EOSM.202-core/
#   build_fork.sh 6D.116 --no-darkroom
#                                 without the in-camera darkroom -> ml-dev/out/fork-6D.116-nodark/
#   build_fork.sh 600D.102 --flash-probe
#                                 the usual build, and Canon's flash properties written to ML/FLASHLOG.TXT as
#                                 they change (fork/src/flashprobe.c): for someone with a pop-up flash to find
#                                 what tells that a flash is ready -> ml-dev/out/fork-600D.102-flashprobe/
#   build_fork.sh EOSM.202 --retract-probe
#                                 M-Film Core, and the EF 50mm f/1.8 STM pulled in when the camera is turned off
#                                 (fork/src/retract.c, ml-dev/RETRACT-PROBE.txt): untried on a camera, it may
#                                 hang there -> ml-dev/out/fork-EOSM.202-retract/
#
# The cameras are the folders under platform/ in magiclantern_simplified; the
# ones M-Film knows are listed in CAMERAS (ml-dev/cameras.txt).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="${ML_SRC:-$HOME/ml/magiclantern_simplified}"
PLAT="${1:-EOSM.202}"
NODARK=""
CORE=""
PROBE=""
RETRACT=""
MODULE="--module"
for a in "${@:2}"; do
    case "$a" in
        --no-darkroom) NODARK="--no-darkroom" ;;
        --built-in)    MODULE="" ;;
        --core)        CORE="--core"; MODULE="" ;;
        --flash-probe) PROBE="--flash-probe" ;;
        --retract-probe) RETRACT="--retract-probe"; CORE="--core"; MODULE="" ;;
        --module)      ;;               # what it does anyway (it was an option until 0.1.6)
        *) echo "unknown option $a"; exit 1 ;;
    esac
done
TAG="${NODARK:+-nodark}"
if [ -n "$CORE" ]; then TAG="$TAG-core"; elif [ -z "$MODULE" ]; then TAG="$TAG-builtin"; fi
if [ -n "$PROBE" ]; then TAG="$TAG-flashprobe"; fi
if [ -n "$RETRACT" ]; then TAG="${NODARK:+-nodark}-retract"; fi
if [ "$PLAT" = "EOSM.202" ] && [ -z "$TAG" ]; then OUT="$HERE/out/fork"; else OUT="$HERE/out/fork-$PLAT$TAG"; fi
LOG="${LOG:-$HOME/ml/build_fork_$PLAT$TAG.log}"

# What the build needs besides the compiler, checked here rather than found
# missing after the long make:
#   rst2html (docutils)  the modules' help text (ML's modules/readme2modulestrings.py)
#   distutils            imported by that script: from Python 3.12 only setuptools has it
#   numpy                the films' colour tables (films/lut.py)
#   segno                the donation QR codes (filmos/tools/genqr.py)
#   zip, unzip           ML's make zips the card files (platform/Makefile), and they come out of it
# setup_wsl.sh installs them with apt: Ubuntu's own python3 has no pip, and pip
# won't install into it (PEP 668). In a venv, or the Python CI sets up, pip does.
APT=""
PIP=""
need() { APT="$APT $1"; PIP="$PIP${2:+ $2}"; }
command -v rst2html > /dev/null || command -v rst2html5 > /dev/null || command -v rst2html.py > /dev/null \
    || command -v rst2html5.py > /dev/null || need python3-docutils docutils
python3 -c "from distutils.spawn import find_executable" 2> /dev/null || need python3-setuptools setuptools
python3 -c "import numpy" 2> /dev/null || need python3-numpy numpy
python3 -c "import segno" 2> /dev/null || need python3-segno segno
command -v zip > /dev/null || need zip
command -v unzip > /dev/null || need unzip
if [ -n "$APT" ]; then
    echo "the build needs:$APT"
    echo "  on Ubuntu / WSL: sudo apt-get install$APT   (setup_wsl.sh installs them all)"
    if [ -n "$PIP" ]; then echo "  in a venv:       python3 -m pip install$PIP"; fi
    exit 1
fi

cp "$HERE"/fork/src/filmroll.{c,h} "$HERE"/fork/src/filmhook.c "$HERE"/fork/src/flashprobe.c "$HERE"/fork/src/retract.c "$HERE"/filmos/fos*.{c,h} "$SRC/src/"
sed -i 's/\r$//' "$SRC"/src/filmroll.{c,h} "$SRC"/src/filmhook.c "$SRC"/src/flashprobe.c "$SRC"/src/retract.c "$SRC"/src/fos*.{c,h}
# M-Film's version, one for the camera and the program (VERSION at the top of the repository)
VERSION=$(tr -d ' \r\n' < "$HERE/../VERSION")
printf '#define MFILM_VERSION "%s"\n' "$VERSION" > "$SRC/src/fos_version.h"
echo "M-Film $VERSION"
# this camera's own changes to Magic Lantern, where the base hasn't got them (fork/ml-patches/README.md).
# An earlier build in the same checkout leaves apply_fork.py's edits on shared files (boot-d45-am.c) and on
# platform/$PLAT/, which would block both git apply and its reverse check: step them back while checking.
PATCHES=("$HERE"/fork/ml-patches/"$PLAT"/*.patch)
if [ -e "${PATCHES[0]}" ]; then
    python3 "$HERE/fork/apply_fork.py" --undo "$SRC" "$PLAT"
    for P in "${PATCHES[@]}"; do
        if git -C "$SRC" apply --reverse --check "$P" 2> /dev/null; then
            echo "camera patch $(basename "$P"): already in the checkout"
        else
            git -C "$SRC" apply --whitespace=nowarn "$P" || { echo "camera patch $(basename "$P") doesn't apply to $SRC"; exit 1; }
            echo "camera patch $(basename "$P"): applied"
        fi
    done
fi
python3 "$HERE/fork/apply_fork.py" "$SRC" "$PLAT" $NODARK $MODULE $CORE $PROBE $RETRACT

cd "$SRC/platform/$PLAT"
make clean >/dev/null
# Core has no module loader (TCC): the film OS is built in and is all there is
if [ -n "$CORE" ]; then NOMODS="CONFIG_TCC=n CONFIG_MODULES=n"; else NOMODS=""; fi
make -j"$(nproc)" FATAL_WARNINGS=y $NOMODS > "$LOG" 2>&1 || true
grep -E "error:|warning:" "$LOG" | grep -v "#warning FIXME" || true

ZIP=$(ls -t build/*.zip 2>/dev/null | head -1 || true)
if [ -z "$ZIP" ]; then
    echo "no zip produced, see $LOG; its end:"
    tail -60 "$LOG"
    exit 1
fi

# What autoexec.bin takes at boot: the camera gives ML everything from
# RESTARTSTART to the end of its bss out of Canon's own memory, and with too
# much it hangs at power on (card LED stays lit). The limit is known only
# where someone has found it on the camera (cameras.txt): on the EOS M,
# 727072 bytes is the largest build known to start (2026-10).
LIMIT=$(awk -v p="$PLAT" '$1 == p { print $3 }' "$HERE/cameras.txt")
RESTART=$(sed -n 's/^RESTARTSTART *= *//p' Makefile)
BSS_END=0x$(arm-none-eabi-nm build/magiclantern | awk '$3 == "_bss_end" { print $1 }')
USED=$((BSS_END - RESTART))
if [ -n "$LIMIT" ] && [ "$LIMIT" != "-" ]; then
    echo "ML takes $USED bytes at boot (limit $LIMIT)"
    if [ "$USED" -gt "$LIMIT" ]; then
        echo "TOO BIG: the camera may not start. Move code or data out of autoexec.bin."
        exit 1
    fi
else
    echo "ML takes $USED bytes at boot (no limit known for $PLAT yet: if the camera hangs at power on, it is too big)"
fi
mkdir -p "$HERE/out" && echo "$USED" > "$HERE/out/.size-$PLAT$TAG"

rm -rf "$OUT" && mkdir -p "$OUT"
(cd "$OUT" && unzip -q "$SRC/platform/$PLAT/$ZIP")
# Core: none of Magic Lantern's extras on the card (no modules, scripts or crop marks: nothing could use them)
if [ -n "$CORE" ]; then
    for D in modules scripts cropmks doc; do rm -rf "${OUT:?}/ML/$D"; done
fi
# modules that must never reach this camera's card (fork/ml-patches/<camera>/no-modules)
NOMOD="$HERE/fork/ml-patches/$PLAT/no-modules"
if [ -f "$NOMOD" ]; then
    for M in $(sed 's/#.*//' "$NOMOD"); do
        if [ -n "$(find "$OUT" -iname "$M.mo")" ]; then
            echo "$M.mo is in the card files, and must not be on a $PLAT ($NOMOD)"; exit 1
        fi
    done
fi

if [ -n "$MODULE" ]; then
    # the film OS as ML/modules/filmos.mo, built for this camera only (fork/module/Makefile)
    MOD="$SRC/modules/filmos"
    # every setting filmroll.c keeps must be in the module's list too, or the module forgets it at power off
    UNSAVED=$(comm -23 <(grep -o 'CONFIG_INT("filmroll\.[a-z_]*", *[a-z_]*' "$HERE/fork/src/filmroll.c" | sed 's/.*, *//' | sort) \
                       <(grep -o 'MODULE_CONFIG([a-z_]*)' "$HERE/fork/src/filmos_mod.h" | sed 's/MODULE_CONFIG(\(.*\))/\1/' | sort))
    if [ -n "$UNSAVED" ]; then
        echo "settings in filmroll.c missing from MODULE_CONFIGS in fork/src/filmos_mod.h:"; echo "$UNSAVED"; exit 1
    fi
    rm -rf "$MOD" && mkdir -p "$MOD"
    cp "$HERE"/fork/module/{Makefile,README.rst} "$HERE"/fork/src/filmroll.{c,h} "$HERE"/fork/src/filmos_mod.h \
       "$HERE"/filmos/fos*.{c,h} "$SRC"/src/fos_version.h "$MOD/"
    sed -i 's/\r$//' "$MOD"/*.c "$MOD"/*.h
    OBJS="filmroll.o fos_gfx.o fos_film.o fos_ui.o fos_shelf.o fos_spr.o fos_pages.o fos_hud.o fos_print.o fos_lang.o"
    if [ -n "$NODARK" ]; then OBJS="$OBJS fos_nodark.o"; else OBJS="$OBJS fos_dark.o fos_dev.o fos_lab.o fos_looks.o fos_jpeg.o"; fi
    make -C "$MOD" FILMOS_PLATFORM="$PLAT" FILMOS_OBJS="$OBJS" FATAL_WARNINGS=y >> "$LOG" 2>&1 || { tail -40 "$LOG"; echo "the film OS module didn't build, see $LOG"; exit 1; }
    # Only the module's entry points stay global: the loader refuses a module that defines a name
    # autoexec.bin already has (libgcc's helpers, pulled in with __powisf2).
    arm-none-eabi-objcopy --wildcard --keep-global-symbol='__module_*' \
        --keep-global-symbol=filmos_key_used --keep-global-symbol=filmos_menu_open \
        --keep-global-symbol=filmos_overlays "$MOD/build/filmos.mo"
    # libgcc's and libm's unwind tables: Magic Lantern's TCC crashes loading them, and the camera
    # hangs in its module loader with no film OS and no Modules tab (#46, #48). Nothing unwinds here.
    arm-none-eabi-objcopy --remove-section='.ARM.exidx*' --remove-section='.rel.ARM.exidx*' \
        --remove-section='.ARM.extab*' --remove-section='.rel.ARM.extab*' "$MOD/build/filmos.mo"
    if arm-none-eabi-readelf -SW "$MOD/build/filmos.mo" | grep -q "\.ARM\.ex"; then
        echo "the film OS module still has unwind tables, which the camera's loader can't load"; exit 1
    fi
    arm-none-eabi-readelf -sW "$MOD/build/filmos.mo" | awk '$5 == "GLOBAL" && $7 == "UND" {print $8}' | sort -u > "$MOD/build/filmos.dep"
    # every symbol the module needs must be in this camera's autoexec.bin, or the loader refuses it
    # the symbol file the camera's module loader reads (5D2_212.sym, t3_105.sym on the 1100D, EOSM2103.SYM on the EOS M2 ...)
    SYM="$OUT/ML/modules/$(cd "$SRC/platform/$PLAT/build" && find . -maxdepth 1 -iname '*.sym' -printf '%f\n' | grep -v '^magiclantern.sym$' | head -1)"
    [ -f "$SYM" ] || { echo "no symbol file for $PLAT in the card files"; exit 1; }
    MISSING=$(comm -23 <(sort -u "$MOD/build/filmos.dep") <(awk '{print $2}' "$SYM" | sort -u))
    if [ -n "$MISSING" ]; then
        echo "the film OS module needs symbols this camera's Magic Lantern doesn't export:"; echo "$MISSING"
        exit 1
    fi
    CLASH=$(comm -12 <(arm-none-eabi-readelf -sW "$MOD/build/filmos.mo" | awk '$5 == "GLOBAL" && $7 != "UND" {print $8}' | sort -u) <(awk '{print $2}' "$SYM" | sort -u))
    if [ -n "$CLASH" ]; then
        echo "the film OS module defines names autoexec.bin already has:"; echo "$CLASH"
        exit 1
    fi
    # link it as the camera's loader will, with ML's own TCC, where qemu-arm can run it (fork/module/linktest.c)
    if command -v qemu-arm > /dev/null; then
        arm-none-eabi-gcc -march=armv5te -O1 -I"$SRC/tcc" -o "$MOD/build/linktest" "$HERE/fork/module/linktest.c" \
            "$SRC/platform/$PLAT/build/tcc/libtccx.o" --specs=rdimon.specs -lc -lrdimon -lm >> "$LOG" 2>&1 \
            || { echo "linktest didn't build, see $LOG"; exit 1; }
        # semihosting hands the program its command line as one string, split at spaces: so only names
        # without a path go to it (a checkout under "Claude Projects" broke here)
        cp "$SYM" "$MOD/build/camera.sym"
        (cd "$MOD/build" && qemu-arm -cpu arm926 ./linktest filmos.mo camera.sym) || { echo "the camera's loader wouldn't take the film OS module"; exit 1; }
    else
        echo "(no qemu-arm: the module isn't link-tested; apt install qemu-user)"
    fi
    # next to ML's own modules, in the zip's spelling (the card doesn't care, a computer unzipping it does)
    mkdir -p "$OUT/ML/modules" "$OUT/ML/SETTINGS"
    cp "$MOD/build/filmos.mo" "$OUT/ML/modules/filmos.mo"
    : > "$OUT/ML/SETTINGS/filmos.en"        # enabled: ML's menu, where modules are switched on, is the film OS's
    echo "film OS module: $(stat -c %s "$OUT/ML/modules/filmos.mo") bytes, loaded after boot"
fi

# the film OS fonts, loaded from the card after boot
gcc -O2 -I"$HERE/filmos" -o "$HOME/ml/fontblob" "$HERE/filmos/tools/fontblob.c"
mkdir -p "$OUT/ML/data"
"$HOME/ml/fontblob" "$OUT/ML/data/FOSFONT.BIN"

# the films beyond the built-in eight (films/films.py, tools/catalog.py)
F="$HERE/filmos"
python3 "$F/tools/genfilms.py" "$OUT/ML/data/FOSFILMS.BIN"

# the donation links in donate.txt as QR codes
python3 "$F/tools/genqr.py" "$HERE/donate.txt" "$OUT/ML/data/FOSQR.BIN"

# the canister labels, drawn once from the art of M-Film for Sony (tools/gencans.py, cans/README.md)
cp "$F/cans/FOSCANS.BIN" "$OUT/ML/data/FOSCANS.BIN"

# the languages: a file each, made from lang/<code>.txt by tools/i18n/pack.py and kept in the repository
mkdir -p "$OUT/ML/data/LANG"
cp "$F"/lang/pack/*.BIN "$OUT/ML/data/LANG/"

# every film's colour table: the camera makes none itself, and stops with
# "no colour table" if one is missing or is not for its look. Mixed from
# the look, or baked from the film's LUT where it has one
# (films/getluts.py fetches the Film-Luts ones; your own go in films/luts/)
[ -d "$HERE/films/luts/filmluts" ] || python3 "$HERE/films/getluts.py"
gcc -O2 -std=gnu99 -DFOS_DEV_TEST -I"$F" -o "$HOME/ml/devtest" "$F"/sim/devtest.c "$F"/sim/port_files.c \
    "$F"/sim/films.c "$F"/fos_dev.c "$F"/fos_print.c "$F"/fos_looks.c "$F"/fos_film.c "$F"/fos_gfx.c "$F"/fos_jpeg.c -lm
# devtest runs inside the card's ML/ with short paths: the darkroom keeps its
# paths in 128 bytes, as on the camera, and with the full ones of a checkout
# deep in the disk the tables and samples went somewhere else without a word
# tools/gentables.py is the one place tables are made: it fails if a film is left without one, or if
# the Film-Luts LUTs were not fetched. The list of them (file, film, source, SHA-256) goes beside the
# builds, not on the card: the same tables are published for the desktop darkroom (#124).
mkdir -p "$OUT/ML/DARKROOM"
python3 "$F/tools/gentables.py" "$OUT/ML/DARKROOM" --films "$OUT/ML/data/FOSFILMS.BIN" --devtest "$HOME/ml/devtest" \
    --index "$HERE/out/TABLES.txt"

# the shelf's samples (PLAY on the shelf): one photo developed with every
# film, with the tables above, as the camera's darkroom would. The prints
# don't depend on the camera, so every camera gets the same ones.
mkdir -p "$OUT/ML/SAMPLES"
CR2=$(realpath --relative-to="$OUT/ML" "$HERE/films/sample/SAMPLE.CR2")
(cd "$OUT/ML" && FOS_FILMS=data/FOSFILMS.BIN FOS_LUT_DIR=DARKROOM "$HOME/ml/devtest" -S "$CR2" SAMPLES)

# with no darkroom, the colour tables were only for the samples: the card is done
if [ -n "$NODARK" ]; then
    rm -rf "$OUT/ML/DARKROOM"
    python3 "$F/tools/genfilms.py" "$OUT/ML/data/FOSFILMS.BIN"
    echo "== card files in $OUT (no darkroom) =="
else
    echo "== card files in $OUT =="
fi
# the first 60 (sed reads to the end: head stops reading, and a sort still
# writing the rest of a listing over 4 KB then dies of SIGPIPE, which
# pipefail made the whole build's exit code, 141, after it had worked)
(cd "$OUT" && find . -maxdepth 3 | sort | sed -n 1,60p)

# The fork's changes to ML as this build made them, to read: the sources in
# filmos/ and fork/src/ with apply_fork.py are what builds it. Only this
# camera's platform files are in it (an ML checkout keeps the ones earlier
# builds applied for other cameras).
PATCH="$HERE/out/film-mode-$PLAT$TAG.patch"
(cd "$SRC" && git add -A src/filmroll.c src/filmroll.h src/filmhook.c src/fos*.c $(ls src/fos*.h | grep -v fos_version.h) \
    && git diff ed3e7c0df -- src "platform/$PLAT" modules/Makefile > "$PATCH")
echo "patch: $PATCH"
