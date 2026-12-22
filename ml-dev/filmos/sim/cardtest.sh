#!/usr/bin/env bash
# The darkroom on a card of problem rolls (mkcard.sh --problems): it develops
# what it can, and says why it can't the rest; Delete roll takes exactly
# what it says, and what it couldn't is still there to delete again; a card
# that can't take long folder names keeps no empty ones (#65); a roll
# developed again keeps its folder; a broken RAW fails and says why, or
# develops as far as it goes, and the sample RAW develops. Fails if a line
# is missing or a file is wrong.
#   ./cardtest.sh
#   ./cardtest.sh --sanitize   the same with the simulator and devtest built with ASan and UBSan
#                              (out/sim-san, out/devtest-san): anything they find fails it
set -euo pipefail
cd "$(dirname "$0")"
case "${1:-}" in
    "") san= ;;
    --sanitize) san=-san ;;
    *) echo "usage: $0 [--sanitize]" >&2; exit 2 ;;
esac
make -s "out/sim$san" "out/devtest$san" out/mkcr2
sim=./out/sim$san devtest=./out/devtest$san
# what the sanitizers say: a report's first line, the summary at its end, or that they broke down
san_report='runtime error: |(ERROR|SUMMARY): [A-Za-z]+Sanitizer|Sanitizer:? (CHECK failed|has encountered a fatal error)'
# and what a program they stop ends with: not their usual 1, devtest's for a frame it can't develop
san_exit=99
if [ -n "$san" ]; then
    # what they find stops the program (the Makefile's -fno-sanitize-recover; a Mac's would abort
    # it), a leak as it ends, and the stack goes in the log
    san_opts=exitcode=$san_exit:abort_on_error=0
    export ASAN_OPTIONS=$san_opts UBSAN_OPTIONS=$san_opts:print_stacktrace=1
    # an ordinary build in their place would find nothing, and pass
    for f in "$sim" "$devtest"; do
        syms=$(nm "$f")
        [[ $syms == *__asan_init* && $syms == *__ubsan_handle_* ]] \
            || { echo "FAIL  $f is not built with ASan and UBSan: remove it and run this again"; exit 1; }
    done
fi
CARD=out/cardp ./mkcard.sh --problems >/dev/null
rm -rf out/frames/problems out/cardtest-gap.log out/cardtest-gone.log && mkdir -p out/frames/problems
log=out/cardtest.log
# what they find in the simulator stops it, and the test with it: on the way out of a failed test,
# the first report in each log, and where
trap 'st=$?
      [ $st = 0 ] || grep -m1 -hE -A15 "$san_report" "$log" out/cardtest-gap.log out/cardtest-gone.log 2>/dev/null || :
      [ $st != $san_exit ] || echo "cardtest: ASan or UBSan stopped the simulator (log: sim/out/cardtest*.log)"
      exit $st' EXIT
FOS_CARD=out/cardp/ "$sim" scenes/darkroom_problems.txt out/frames/problems > "$log" 2>&1

fail=0
expect() {
    if grep -qF -- "$2" "$log"; then echo "ok    $1"
    else echo "FAIL  $1: no \"$2\""; fail=1; fi
}
reject() {        # an extended regex
    if grep -qE -- "$2" "$log"; then echo "FAIL  $1: \"$2\""; fail=1
    else echo "ok    $1"; fi
}

# a roll shot as JPEG: each frame says so, and names the JPEG
expect "JPEG roll: frame 1 is a JPEG"       "roll 006 frame 1: shot as JPEG, no RAW: out/cardp/DCIM/100CANON/IMG_0501.JPG"
expect "JPEG roll: frame 4 is a JPEG"       "roll 006 frame 4: shot as JPEG, no RAW: out/cardp/DCIM/100CANON/IMG_0504.JPG"
# Adobe RGB (_MG_): found by Canon's name; the deleted one is named that way too
expect "Adobe RGB: frame 1 found"           "roll 007 frame 1 developed"
expect "Adobe RGB: deleted, by Canon's name" "roll 007 frame 2: no RAW file out/cardp/DCIM/100CANON/_MG_0506.CR2"
expect "Adobe RGB: frame 4 found"           "roll 007 frame 4 developed"
# across IMG_9999 -> IMG_0001: each frame in its own folder's log
expect "9999 wrap: all four RAWs"           "roll 008 (gold200): 4 frames, 4 RAW files"
reject "9999 wrap: nothing missing"         "roll 008 frame [0-9]+: (no RAW|shot as JPEG)"
for f in 1 2 3 4; do expect "9999 wrap: frame $f developed" "roll 008 frame $f developed"; done
# Canon shot into a folder another device left (100DMCR6), the log is in 100CANON: found there (#220)
expect "Another device's folder: all three RAWs" "roll 013 (portra800): 3 frames, 3 RAW files"
reject "Another device's folder: nothing missing" "roll 013 frame [0-9]+: (no RAW|shot as JPEG)"
for f in 1 2 3; do expect "Another device's folder: frame $f developed" "roll 013 frame $f developed"; done

# Develop again (RIGHT on a developed roll, 008): its prints go, then all four frames are developed anew
# from its RAW files, and it is developed again, prints and all
alog=out/cardtest-again.log
FOS_CARD=out/cardp/ "$sim" scenes/darkroom_again.txt - > "$alog" 2>&1
if grep -qF "lab: roll 008: deleted prints, 0 left" "$alog" && [ "$(grep -c 'roll 008 frame [1-4] developed' "$alog")" = 4 ] \
   && [ -f out/cardp/ML/DARKROOM/R008/SHEET.BMP ]; then
    echo "ok    Develop again: a developed roll's prints made anew"
else
    echo "FAIL  Develop again: roll 008 was not developed again"; fail=1
fi
rm -f "$alog"

# Delete roll, on the card just developed: the files that go are exactly
# the ones listed, and nothing else changes. (The rolls were developed at the
# simulator's print size, medium: each print has its zoom file, Fnn.ZOM.)
listing() { (cd "$1" && find . | grep -v '/LOOK[0-9]*\.LUT$' | sort); }
dcard=out/cardp
deletes() {     # deletes <what> <scene> <path that goes>...   (on $dcard)
    local what=$1 scene=$2; shift 2
    listing $dcard > out/del-before.txt
    FOS_CARD=$dcard/ "$sim" "scenes/$scene.txt" - >> "$log" 2>&1
    listing $dcard > out/del-after.txt
    printf '%s\n' "$@" | sed '/^$/d' | sort > out/del-want.txt
    comm -23 out/del-before.txt out/del-after.txt > out/del-gone.txt
    comm -13 out/del-before.txt out/del-after.txt > out/del-new.txt
    if cmp -s out/del-want.txt out/del-gone.txt && [ ! -s out/del-new.txt ]; then echo "ok    $what"
    else
        echo "FAIL  $what"; fail=1
        diff out/del-want.txt out/del-gone.txt | sed 's/^</  should have gone:/; s/^>/  shouldn'"'"'t have gone:/' | grep '^ ' || true
        sed 's/^/  new: /' out/del-new.txt
    fi
}
# asked, then not confirmed: nothing goes
deletes "Delete roll: not confirmed" delete_cancel ""
# prints only (007, Adobe RGB, frame 2 deleted): its JPEG folder and the darkroom's prints
deletes "Delete roll: prints only" delete_prints \
    "./DCIM/Oct1002 Ektar100" "./DCIM/Oct1002 Ektar100/ROLL007.TXT" "./DCIM/Oct1002 Ektar100/_MG_0505.JPG" \
    "./DCIM/Oct1002 Ektar100/_MG_0507.JPG" "./DCIM/Oct1002 Ektar100/_MG_0508.JPG" \
    ./ML/DARKROOM/R007 ./ML/DARKROOM/R007/F01.BMP ./ML/DARKROOM/R007/F03.BMP ./ML/DARKROOM/R007/F04.BMP \
    ./ML/DARKROOM/R007/F01.ZOM ./ML/DARKROOM/R007/F03.ZOM ./ML/DARKROOM/R007/F04.ZOM \
    ./ML/DARKROOM/R007/SHEET.BMP
expect "Delete roll: prints only, logged"   "lab: roll 007: deleted prints, 0 left"
# the whole roll (008, across IMG_9999) where IMG_9999's RAW and its print
# in DCIM can't be removed: the rest of it goes; its logs and the print
# folder's tag stay, so it is still there to delete again
FOS_KEEP=IMG_9999 deletes "Delete roll: whole roll, files that can't go" delete_whole \
    ./DCIM/100CANON/IMG_9998.CR2 ./DCIM/101CANON/IMG_0001.CR2 ./DCIM/101CANON/IMG_0002.CR2 \
    "./DCIM/Oct1003 Gold200/IMG_0001.JPG" "./DCIM/Oct1003 Gold200/IMG_0002.JPG" "./DCIM/Oct1003 Gold200/IMG_9998.JPG" \
    ./ML/DARKROOM/R008 ./ML/DARKROOM/R008/F01.BMP ./ML/DARKROOM/R008/F02.BMP ./ML/DARKROOM/R008/F03.BMP \
    ./ML/DARKROOM/R008/F04.BMP ./ML/DARKROOM/R008/SHEET.BMP \
    ./ML/DARKROOM/R008/F01.ZOM ./ML/DARKROOM/R008/F02.ZOM ./ML/DARKROOM/R008/F03.ZOM ./ML/DARKROOM/R008/F04.ZOM
expect "Delete roll: the RAW that can't go is said" "lab: can't remove out/cardp/DCIM/100CANON/IMG_9999.CR2"
expect "Delete roll: ... and counted"       "lab: roll 008: deleted all, 3 left"
# deleted again: the rest of it, the print folder and its tag, the RAW and
# its logs in both DCIM folders
deletes "Delete roll: whole roll across IMG_9999, again" delete_whole \
    "./DCIM/Oct1003 Gold200" "./DCIM/Oct1003 Gold200/IMG_9999.JPG" "./DCIM/Oct1003 Gold200/ROLL008.TXT" \
    ./DCIM/100CANON/IMG_9999.CR2 ./DCIM/100CANON/ROLL_008.TXT ./DCIM/101CANON/ROLL_008.TXT
# the roll in the camera (006 here): nothing goes
deletes "Delete roll: never the roll in the camera" delete_loaded ""
# The roll in the camera rewound from the Darkroom page (SET on it): asked first, and MENU leaves it in
# the camera; SET and SET again rewinds it, once.  No file goes, and it then waits to be developed
# with the others.
rlog=out/cardtest-rewind.log
listing $dcard > out/del-before.txt
FOS_CARD=$dcard/ "$sim" scenes/darkroom_rewind.txt - > "$rlog" 2>&1
listing $dcard > out/del-after.txt
if [ "$(grep -c 'action 1 (0, 0)' "$rlog")" = 1 ] && grep -qE 'darkroom: roll 006 rewound from the list, [1-9][0-9]* to develop' "$rlog" \
   && cmp -s out/del-before.txt out/del-after.txt; then
    echo "ok    Darkroom: the roll in the camera rewound from the list, once, and it waits"
else
    echo "FAIL  Darkroom: the roll in the camera was not rewound from the list as asked"; grep -E 'action|rewound' "$rlog" || true; fail=1
fi
rm -f "$rlog"
# the whole roll (007) once its prints are gone: straight to "sure?"; Canon's _MG_ names
deletes "Delete roll: whole roll in Adobe RGB" delete_whole \
    ./DCIM/100CANON/_MG_0505.CR2 ./DCIM/100CANON/_MG_0507.CR2 ./DCIM/100CANON/_MG_0508.CR2 ./DCIM/100CANON/ROLL_007.TXT
# the whole roll shot as JPEG (006): Canon's JPEGs are its frames
deletes "Delete roll: whole roll shot as JPEG" delete_whole \
    ./DCIM/100CANON/IMG_0501.JPG ./DCIM/100CANON/IMG_0502.JPG ./DCIM/100CANON/IMG_0503.JPG \
    ./DCIM/100CANON/IMG_0504.JPG ./DCIM/100CANON/ROLL_006.TXT \
    "./DCIM/Oct1001 Portra400" "./DCIM/Oct1001 Portra400/ROLL006.TXT" ./ML/DARKROOM/R006 ./ML/DARKROOM/R006/SHEET.BMP
n=$(grep -c "lab: can't remove" "$log" || true)
[ "$n" = 2 ] && echo "ok    Delete roll: nothing else it couldn't" || { echo "FAIL  Delete roll: $n \"can't remove\" lines, not 2"; fail=1; }

# A card that makes a long-named folder but can't write into it (a 550D's
# exFAT card, #65): the prints go in SEP0906-style folders, and no empty
# long-named one is left, however often the rolls are developed (6 and 7
# are developed again: they have frames that can't be)
long_dirs() { find "$1/DCIM" -mindepth 1 -maxdepth 1 -type d -name '* *' | wc -l | tr -d ' '; }    # (BSD wc pads)
CARD=out/cardl ./mkcard.sh --problems >/dev/null
for i in 1 2; do FOS_CARD=out/cardl/ FOS_LONG_DIRS_EMPTY=1 "$sim" scenes/darkroom_problems.txt - >> "$log" 2>&1; done
expect "Long names fail: short folder"      "darkroom: JPEGs in out/cardl/DCIM/OCT1003"
n=$(find out/cardl/DCIM/OCT1003 -name '*.JPG' | wc -l | tr -d ' ')
[ "$n" = 4 ] && echo "ok    Long names fail: 4 JPEGs in OCT1003" || { echo "FAIL  Long names fail: $n JPEGs in OCT1003"; fail=1; }
n=$(long_dirs out/cardl)
[ "$n" = 0 ] && echo "ok    Long names fail: no empty long folders" || { echo "FAIL  Long names fail: $n long folders left"; fail=1; }
# and a camera that can't remove a folder either: one left for each roll (6, 7, 8 and 13), not one
# more each time
CARD=out/cardl ./mkcard.sh --problems >/dev/null
for i in 1 2; do FOS_CARD=out/cardl/ FOS_LONG_DIRS_EMPTY=1 FOS_NO_RMDIR=1 "$sim" scenes/darkroom_problems.txt - >> "$log" 2>&1; done
n=$(long_dirs out/cardl)
[ "$n" = 4 ] && echo "ok    Long names fail, no folder removal: 4 left" || { echo "FAIL  Long names fail, no folder removal: $n left, not 4"; fail=1; }
# there, Delete roll still takes every file of the whole roll (008) and its
# logs: only the folders stay, empty
dcard=out/cardl FOS_NO_RMDIR=1 deletes "Delete roll, no folder removal: every file" delete_whole \
    ./DCIM/100CANON/IMG_9998.CR2 ./DCIM/100CANON/IMG_9999.CR2 ./DCIM/100CANON/ROLL_008.TXT \
    ./DCIM/101CANON/IMG_0001.CR2 ./DCIM/101CANON/IMG_0002.CR2 ./DCIM/101CANON/ROLL_008.TXT \
    ./DCIM/OCT1003/IMG_0001.JPG ./DCIM/OCT1003/IMG_0002.JPG ./DCIM/OCT1003/IMG_9998.JPG ./DCIM/OCT1003/IMG_9999.JPG \
    ./DCIM/OCT1003/ROLL008.TXT ./ML/DARKROOM/R008/F01.BMP ./ML/DARKROOM/R008/F02.BMP ./ML/DARKROOM/R008/F03.BMP \
    ./ML/DARKROOM/R008/F04.BMP ./ML/DARKROOM/R008/SHEET.BMP \
    ./ML/DARKROOM/R008/F01.ZOM ./ML/DARKROOM/R008/F02.ZOM ./ML/DARKROOM/R008/F03.ZOM ./ML/DARKROOM/R008/F04.ZOM
expect "Delete roll, no folder removal: the folders counted" "lab: roll 008: deleted all, 2 left"

# A roll developed again finds its folder whichever of the day's names it
# has: here "Oct1002 Ektar100 2", the first name free again (another roll
# of that day deleted since). No second folder, no frame developed again.
CARD=out/cardg ./mkcard.sh --problems >/dev/null
FOS_CARD=out/cardg/ "$sim" scenes/darkroom_problems.txt - >> "$log" 2>&1
mv "out/cardg/DCIM/Oct1002 Ektar100" "out/cardg/DCIM/Oct1002 Ektar100 2"
FOS_CARD=out/cardg/ "$sim" scenes/darkroom_problems.txt - > out/cardtest-gap.log 2>&1
cat out/cardtest-gap.log >> "$log"
grep -qF "darkroom: JPEGs in out/cardg/DCIM/Oct1002 Ektar100 2" out/cardtest-gap.log && [ ! -e "out/cardg/DCIM/Oct1002 Ektar100" ] \
    && echo "ok    A gap in the day's names: its own folder" || { echo "FAIL  A gap in the day's names: not its own folder"; fail=1; }
grep -qE "roll 007 frame [0-9]+ developed" out/cardtest-gap.log \
    && { echo "FAIL  A gap in the day's names: frames developed again"; fail=1; } || echo "ok    A gap in the day's names: nothing developed again"

# The battery ran out while developing (#266): what it was writing is there but not whole, 0 bytes
# (the size goes in the folder when a file is closed) or cut short. The darkroom opens, and so do the
# Prints; the roll is waiting again, so Develop all takes it; the frames with a file cut short are
# developed again and only those, and the contact sheet is made whole.
#   roll 008: F01.BMP 0 bytes, F02.BMP and SHEET.BMP cut short, frame 3's JPEG 0 bytes, frame 4's cut short
#   roll 007: no SHEET.BMP, F03.ZOM cut short (a print's zoom file is written before the print: a
#             belt-and-braces case, as only a print cut short leaves the roll waiting)
#   roll 013: its JPEG folder made but empty, its tag not yet written: that folder is the roll's, not a
#             "2" beside it
icard=out/cardi ilog=out/cardtest-cut.log
CARD=$icard ./mkcard.sh --problems >/dev/null
FOS_CARD=$icard/ "$sim" scenes/darkroom_problems.txt - >> "$log" 2>&1
tagged() { dirname "$(ls "$icard"/DCIM/*/"ROLL$1.TXT")"; }
r7=$icard/ML/DARKROOM/R007 r8=$icard/ML/DARKROOM/R008 r13=$icard/ML/DARKROOM/R013
j7=$(tagged 007) j8=$(tagged 008) j13=$(tagged 013)
: > "$r8/F01.BMP"
truncate -s 10000 "$r8/F02.BMP"
truncate -s 5000 "$r8/SHEET.BMP"
: > "$j8/IMG_0001.JPG"
truncate -s $(( $(stat -c %s "$j8/IMG_0002.JPG") / 2 )) "$j8/IMG_0002.JPG"
rm "$r7/SHEET.BMP"
truncate -s 3000 "$r7/F03.ZOM"
rm -r "$j13" && mkdir "$j13"
cut_expect() {
    if grep -qF -- "$2" "$ilog"; then echo "ok    $1"
    else echo "FAIL  $1: no \"$2\""; fail=1; fi
}
reject_cut() { if grep -qE -- "$2" "$ilog"; then echo "FAIL  $1: \"$(grep -m1 -E -- "$2" "$ilog")\""; fail=1; else echo "ok    $1"; fi; }
# whole <file>...: a print or contact sheet, a zoom file or a JPEG as the darkroom writes it, all of it
whole() {
    python3 - "$@" <<'EOF'
import struct, sys
bad = []
for p in sys.argv[1:]:
    try: d = open(p, 'rb').read()
    except OSError: bad.append(p + ' (none)'); continue
    if p.endswith('.BMP'): ok = d[:2] == b'BM' and struct.unpack('<I', d[2:6])[0] == len(d) == 54 + 1024 + 64 + 720 * 480 + 120 * 80 * 3 and b'FOP2' in d[:1200]
    elif p.endswith('.ZOM'): w, h = struct.unpack('<HH', d[4:8]); ok = d[:4] == b'FOZ1' and len(d) == 16 + w * h
    else: ok = len(d) >= 4 and d[:2] == b'\xff\xd8' and d[-2:] == b'\xff\xd9'
    if not ok: bad.append(p + ' (%d bytes)' % len(d))
print(' '.join(bad)); sys.exit(1 if bad else 0)
EOF
}
rc=0; FOS_CARD=$icard/ "$sim" scenes/prints_cut.txt - > "$ilog" 2>&1 || rc=$?
[ $rc = 0 ] && echo "ok    Battery out: the Prints open on a sheet cut short" || { echo "FAIL  Battery out: the Prints stopped the simulator (exit $rc)"; fail=1; }
FOS_CARD=$icard/ "$sim" scenes/darkroom_problems.txt - >> "$ilog" 2>&1
cat "$ilog" >> "$log"
reject_cut "Battery out: nothing goes wrong opening it" "$san_report"
cut_expect "Battery out: roll 008 is waiting again" "darkroom: roll 008 (gold200): 4 frames, 4 RAW files"
for f in 1 2 3 4; do
    cut_expect "Battery out: roll 008 frame $f, a file cut short, said" "darkroom: roll 008 frame $f: developed again, a file of it was cut short"
    cut_expect "Battery out: roll 008 frame $f developed again" "roll 008 frame $f developed"
done
cut_expect "Battery out: roll 007's zoom file cut short, said" "darkroom: roll 007 frame 3: its zoom file was cut short"
cut_expect "Battery out: roll 007 frame 3 developed again" "roll 007 frame 3 developed"
reject_cut "Battery out: roll 007's whole frames not developed again" "roll 007 frame [14] developed"
cut_expect "Battery out: roll 013 is waiting again" "darkroom: roll 013 (portra800): 3 frames, 3 RAW files"
cut_expect "Battery out: roll 013 in its own empty folder" "darkroom: JPEGs in $j13"
[ ! -e "$j13 2" ] && echo "ok    Battery out: no second folder for roll 013" || { echo "FAIL  Battery out: a second folder for roll 013"; fail=1; }
n=$(grep -cE "roll 013 frame [123] developed" "$ilog" || true)
[ "$n" = 3 ] && echo "ok    Battery out: roll 013's JPEGs made again" || { echo "FAIL  Battery out: $n of roll 013's 3 frames developed again"; fail=1; }
[ -f "$j13/ROLL013.TXT" ] && echo "ok    Battery out: roll 013's folder tagged" || { echo "FAIL  Battery out: roll 013's folder has no tag"; fail=1; }
if bad=$(whole "$r8"/F0[1-4].BMP "$r8"/F0[1-4].ZOM "$r8/SHEET.BMP" "$j8"/IMG_*.JPG "$r7"/F0[134].ZOM "$r7/SHEET.BMP" \
         "$r13"/F0[1-3].BMP "$r13/SHEET.BMP" "$j13"/_MG_05{09,10,11}.JPG); then
    echo "ok    Battery out: every print, zoom file, JPEG and contact sheet whole again"
else echo "FAIL  Battery out: not whole: $bad"; fail=1; fi
# and once whole, developing again leaves them be
FOS_CARD=$icard/ "$sim" scenes/darkroom_problems.txt - > "$ilog" 2>&1
cat "$ilog" >> "$log"
reject_cut "Battery out: once whole, nothing developed again" "roll (007|008|013) frame [0-9]+ developed"
rm -f "$ilog"

# Stopped while a frame's big print was being written (#270): with MENU and SET, or the darkroom left as the
# camera turns off on a flat battery. Its JPEG and zoom file were only begun: they go, rather than a JPEG
# ended with FF D9 all the same, which looked whole (v0.2.7 left one: IMG_8677), and the frame is
# developed again
for how in stop off; do
    CARD=$icard ./mkcard.sh --problems >/dev/null
    FOS_CARD=$icard/ "$sim" scenes/develop_${how}_big.txt - > "$ilog" 2>&1
    j13=$(sed -n 's/.*darkroom: JPEGs in //p' "$ilog" | head -1)
    cut_expect "Stopped enlarging ($how): said" "dev: frame 1 stopped while enlarging: its JPEG and zoom file removed"
    [ -n "$j13" ] && [ ! -e "$j13/_MG_0509.JPG" ] && [ ! -e "$r13/F01.ZOM" ] && [ ! -e "$r13/F01.BMP" ] \
        && echo "ok    Stopped enlarging ($how): no JPEG, zoom file or print of the frame" \
        || { echo "FAIL  Stopped enlarging ($how): $(ls "$j13" "$r13" 2>&1 | tr '\n' ' ')"; fail=1; }
    FOS_CARD=$icard/ "$sim" scenes/darkroom_problems.txt - >> "$ilog" 2>&1
    cat "$ilog" >> "$log"
    reject_cut "Stopped enlarging ($how): nothing goes wrong" "$san_report"
    cut_expect "Stopped enlarging ($how): the frame developed again" "roll 013 frame 1 developed"
    bad=$(whole "$j13/_MG_0509.JPG" "$r13/F01.ZOM" "$r13/F01.BMP" "$r13/SHEET.BMP") \
        && echo "ok    Stopped enlarging ($how): its files whole" || { echo "FAIL  Stopped enlarging ($how): not whole: $bad"; fail=1; }
done

# A card v0.2.7 was stopped on in the middle of a big print, as #270's: its JPEG cut short and ended with
# FF D9, its zoom file cut short, no print (frame 1 of roll 008, and of 007) or the print whole (frame 2 of
# 008), and the rolls have no contact sheet. The Prints open on roll 008's first print, not a black page,
# and the wheel to roll 007 does the same; the darkroom finds those frames by their zoom files and,
# developing small prints (no zoom files), still makes their JPEGs again; nothing else is developed
CARD=$icard ./mkcard.sh --problems >/dev/null
FOS_CARD=$icard/ "$sim" scenes/darkroom_problems.txt - >> "$log" 2>&1
j7=$(tagged 007) j8=$(tagged 008)
half() { head -c $(( $(stat -c %s "$1") / 8 )) "$1" > "$1.t" && printf '\377\331' >> "$1.t" && mv "$1.t" "$1"; }
half "$j8/IMG_9998.JPG"; truncate -s 3000 "$r8/F01.ZOM"; rm "$r8/F01.BMP"
half "$j8/IMG_9999.JPG"; truncate -s 3000 "$r8/F02.ZOM"
half "$j7/_MG_0505.JPG"; truncate -s 3000 "$r7/F01.ZOM"; rm "$r7/F01.BMP"
rm "$r8/SHEET.BMP" "$r7/SHEET.BMP"
halves=$(echo $(stat -c %s "$j8/IMG_9998.JPG" "$j8/IMG_9999.JPG" "$j7/_MG_0505.JPG"))
rc=0; FOS_CARD=$icard/ "$sim" scenes/prints_sheetless.txt - > "$ilog" 2>&1 || rc=$?
[ $rc = 0 ] && echo "ok    v0.2.7's cut JPEG: the Prints open" || { echo "FAIL  v0.2.7's cut JPEG: the Prints stopped the simulator (exit $rc)"; fail=1; }
cut_expect "v0.2.7's cut JPEG: the Prints open on roll 008's first print" "prints: roll 008 has no contact sheet: its prints, from frame 2"
cut_expect "v0.2.7's cut JPEG: the wheel to roll 007, on its first print" "prints: roll 007 has no contact sheet: its prints, from frame 3"
reject_cut "v0.2.7's cut JPEG: no print looked for that isn't there" "can't load .*/(R008/F01|R007/)"
FOS_CARD=$icard/ FOS_SIZE=0 "$sim" scenes/darkroom_problems.txt - >> "$ilog" 2>&1
cat "$ilog" >> "$log"
reject_cut "v0.2.7's cut JPEG: nothing goes wrong" "$san_report"
for rf in "008 frame 1" "008 frame 2" "007 frame 1"; do
    cut_expect "v0.2.7's cut JPEG: roll $rf's zoom file cut short, said" "darkroom: roll $rf: its zoom file was cut short"
    cut_expect "v0.2.7's cut JPEG: roll $rf developed again" "roll $rf developed"
done
reject_cut "v0.2.7's cut JPEG: the whole frames not developed again" "roll (008 frame [34]|007 frame [34]|013 frame [0-9]+) developed"
reject_cut "v0.2.7's cut JPEG: no whole file taken as cut short" "roll (008 frame [34]|007 frame [34]|013 frame [0-9]+).*cut short"
if bad=$(whole "$j8"/IMG_999[89].JPG "$j7/_MG_0505.JPG" "$r8"/F0[12].BMP "$r7/F01.BMP" "$r8/SHEET.BMP" "$r7/SHEET.BMP"); then
    echo "ok    v0.2.7's cut JPEG: its JPEGs, prints and contact sheets whole"
else echo "FAIL  v0.2.7's cut JPEG: not whole: $bad"; fail=1; fi
kept=
for f in "$j8/IMG_9998.JPG" "$j8/IMG_9999.JPG" "$j7/_MG_0505.JPG"; do
    set -- $halves; halves=${halves#* }
    [ "$(stat -c %s "$f")" -gt $(( $1 * 2 )) ] || kept="$kept $f"
done
[ -z "$kept" ] && echo "ok    v0.2.7's cut JPEG: made again, not kept" || { echo "FAIL  v0.2.7's cut JPEG: kept:$kept"; fail=1; }
rm -f "$ilog"

# A roll shot on a film that has since left the shelf (the cinema print films,
# #126): it is listed by the name in its log and not developed as some other
# film; its RAWs stay; the roll beside it develops
CARD=out/cardx ./mkcard.sh --gone >/dev/null
rm -rf out/frames/gone
FOS_CARD=out/cardx/ "$sim" scenes/darkroom_problems.txt out/frames/gone > out/cardtest-gone.log 2>&1
cat out/cardtest-gone.log >> "$log"
grep -qF "roll 004 frame 1: its film (kodak2383) is not on the shelf any more" out/cardtest-gone.log \
    && echo "ok    A film that left the shelf: the frame says so" || { echo "FAIL  A film that left the shelf: nothing said"; fail=1; }
if grep -qE "roll 004 frame [0-9]+ developed" out/cardtest-gone.log || ls out/cardx/ML/DARKROOM/R004/F*.BMP >/dev/null 2>&1; then
    echo "FAIL  A film that left the shelf: developed as another film"; fail=1
else echo "ok    A film that left the shelf: not developed as another film"; fi
n=$(find out/cardx/DCIM -name 'IMG_060[12].CR2' | wc -l | tr -d ' ')
[ "$n" = 2 ] && echo "ok    A film that left the shelf: its RAWs are still there" || { echo "FAIL  A film that left the shelf: $n of its 2 RAWs left"; fail=1; }
grep -qE "roll 005 frame 2 developed" out/cardtest-gone.log \
    && echo "ok    A film that left the shelf: the roll beside it develops" || { echo "FAIL  A film that left the shelf: roll 005 did not develop"; fail=1; }

# the sanitizers can say something without stopping the simulator (a leak, with LSAN_OPTIONS=exitcode=0)
[ -z "$san" ] || reject "The simulator: nothing said by ASan or UBSan" "$san_report"

# A broken RAW, as a damaged card or file can have: the frame fails and says
# why, or develops as far as the file goes, and it never reads or writes
# outside what it has, nor goes round forever. (A Huffman table with more codes
# than it has room for was written past the darkroom's lookup, a segment cut
# short was read past its end, and slices of no width went round forever.)
# tools/badcr2.py breaks a good frame in each way it knows; those it only takes
# apart and puts back, or changes in a way the darkroom must take, must still
# develop, every sample right, and those cut short, decoded to nonsense or read
# past their end develop. A frame still going after a minute fails (where
# there is a timeout command: a Mac has none). Reading or writing outside, an
# int running over or a float no int holds shows only with --sanitize; reading
# past the data but inside its buffer shows in neither, and can end differently
# in each (ASan fills new memory with 0xbe, where it is often 0 without it): CI
# runs both.
b=out/badraw
rm -rf "$b" && mkdir -p "$b"
# with the camera's white balance, so its maker note has the colour data as well
./out/mkcr2 "$b/good.CR2" --small --wb 2,1.5 --raw "$b/good.u16" 2>/dev/null
python3 tools/badcr2.py "$b/good.CR2" "$b"
develop() {
    if command -v timeout >/dev/null; then FOS_MIX=1 timeout 60 "$devtest" "$@"; else FOS_MIX=1 "$devtest" "$@"; fi
}
# frame <what> <want> <RAW> <out>   develops the RAW (<out>.fop, <out>.log). <want>: the message it must
#                                   fail with; "develops"; or "ok": it develops, every sample right
frame() {
    local what=$1 want=$2 raw=$3 out=$4 rc=0 found
    set -- "$raw" "$out.fop"
    [ "$want" != ok ] || set -- -r "$b/good.u16" "$@"
    develop "$@" > "$out.log" 2>&1 || rc=$?
    { echo "-- $what ($want)"; cat "$out.log"; } >> "$log"
    if found=$(grep -m1 -E "$san_report" "$out.log"); then echo "FAIL  $what: $found"; fail=1
    elif [ $rc = $san_exit ]; then echo "FAIL  $what: ASan or UBSan stopped it: $(tail -1 "$out.log")"; fail=1
    elif [ $rc = 124 ]; then echo "FAIL  $what: still going after a minute"; fail=1
    elif [ "$want" = ok ] || [ "$want" = develops ]; then
        if [ $rc = 0 ] && { [ "$want" = develops ] || grep -q "decoder: [0-9]* samples, 0 wrong" "$out.log"; }; then
            echo "ok    $what develops"
        else echo "FAIL  $what: $(tail -1 "$out.log") (exit $rc)"; fail=1; fi
    elif [ $rc = 0 ]; then echo "FAIL  $what developed"; fail=1
    elif [ $rc = 1 ] && grep -qxF "$raw: $want" "$out.log"; then echo "ok    $what: $want"
    else echo "FAIL  $what: $(tail -1 "$out.log") (exit $rc)"; fail=1; fi
}
while read -r name want; do frame "A broken RAW: $name" "$want" "$b/$name.CR2" "$b/$name"; done < "$b/LIST.txt"
# Canon's own decoder (M-Film Core's EOS M test): a stand-in that serves the frame's samples in the
# picture's order, and the same four times over as a 16-bit decode would, is found there and only
# there, and the print is the one developed without it
develop -r "$b/good.u16" "$b/good.CR2" "$b/hw0.fop" > "$b/hw0.log" 2>&1
for k in 1 4; do
    FOS_HWDEC=$k develop -r "$b/good.u16" "$b/good.CR2" "$b/hw$k.fop" > "$b/hw$k.log" 2>&1
    line=$(grep -m1 "Canon's decoder" "$b/hw$k.log")
    n=$(echo "$line" | sed -n 's/.*of \([0-9]*\) samples.*/\1/p')
    if [ $k = 1 ]; then want="$n in the picture's, 0 x4"; else want="0 in the picture's, $n x4"; fi
    if [ -n "$n" ] && [ "$n" -gt 0 ] && echo "$line" | grep -qF "$want" && cmp -s "$b/hw0.fop" "$b/hw$k.fop"; then
        echo "ok    Canon's decoder: a stand-in x$k is found in the picture's order, the print unchanged"
    else echo "FAIL  Canon's decoder: stand-in x$k: ${line:-no line} ($(cmp "$b/hw0.fop" "$b/hw$k.fop" 2>&1))"; fail=1; fi
done
# two of the widest frames print right across, not only mkcr2's 1296 columns at the left
expect "The widest frame: its picture worked out" "picture 260,16 16087x864"
expect "The widest frame: from edge to edge"      "picture 0,16 16384x864"
# and a whole RAW from a camera: the EOS M's sample
frame "The sample RAW" develops ../../films/sample/SAMPLE.CR2 "$b/sample"


# The body a frame names is the body it is developed for: a computer build has no camera
# configured, so it reads the frame. A corpus of one body cannot see a binding that is wrong
# for every other, which is what let the EOS M's scale be used for a 6D, so here are two:
# each frame must be developed at its own body's scale, and the two prints must differ.
bd=out/cardtest-body
rm -rf "$bd" && mkdir -p "$bd"
./out/mkcr2 "$bd/m.CR2"  --small --seed 7 2>/dev/null
./out/mkcr2 "$bd/6d.CR2" --small --seed 7 --model "Canon EOS 6D" 2>/dev/null
devtest_abs=$PWD/out/devtest$san
for k in m 6d; do
    ( cd "$bd" && FOS_MIX=1 FOS_DUMP_LIN="$k.lin" FOS_JPEG="$k.jpg" "$devtest_abs" "$k.CR2" "$k.fop" > "$k.log" 2>&1 ) || :
done
if grep -q "white 13600" "$bd/m.log" && grep -q "white 15490" "$bd/6d.log"; then
    echo "ok    A second body: each frame at its own body's scale"
else
    echo "FAIL  A second body: $(grep -h 'dump:' "$bd/m.log" "$bd/6d.log" | tr '\n' ' ')"; fail=1
fi
if [ -s "$bd/m.jpg" ] && [ -s "$bd/6d.jpg" ] && ! cmp -s "$bd/m.jpg" "$bd/6d.jpg"; then
    echo "ok    A second body: two bodies, two prints"
else
    echo "FAIL  A second body:$( [ -s "$bd/m.jpg" ] || echo ' nothing printed for the EOS M frame')$( [ -s "$bd/6d.jpg" ] || echo ' nothing printed for the 6D frame')$( cmp -s "$bd/m.jpg" "$bd/6d.jpg" && echo ' the two prints are the same')"; fail=1
fi

# The shelf: a category switch drops the next shelf's canisters in from above, DROP_REACH rows
# higher than they settle, which is above the status bar. The rows the shelf repairs have to reach
# that high, or the top of a canister is drawn once and never cleared, which is what the reporter of
# #183 sees above the category label. The simulator's clock stands still, so nothing else repaints the
# status bar and the strip is the whole test: rows 0 to 27 (STATUS_H - 8 = 28) must be the same
# whether or not a shelf was switched, byte for byte.
gset=out/frames/ghost-set gsw=out/frames/ghost-sw
rm -rf "$gset" "$gsw"
FOS_CARD=out/cardp/ "$sim" scenes/shelf_settle.txt "$gset" >> "$log" 2>&1
FOS_CARD=out/cardp/ "$sim" scenes/shelf_switch.txt "$gsw" >> "$log" 2>&1
strip() { head -c 20160 "$(ls "$1"/*.idx | tail -1)" > "$2"; }     # 28 rows x 720
strip "$gset" out/ghost-set.bin
strip "$gsw" out/ghost-sw.bin
if cmp -s out/ghost-set.bin out/ghost-sw.bin; then
    echo "ok    The shelf: the status bar survives a category switch"
else
    echo "FAIL  The shelf: the status bar keeps a canister's top after a switch"
    fail=1
fi
rm -f out/ghost-set.bin out/ghost-sw.bin
rm -rf "$gset" "$gsw"

# The shelf opens on the film that will load.  The films loaded last need not hold the one in the
# camera, and with neither that film nor its shelf among them the shelf used to open on the first of
# them: the stock before the chosen one, marked as the selection, and loaded by SET.
sopen=out/cardtest-shelf-open.log
FOS_CARD=out/cardp/ FOS_RECENT=0x0402 "$sim" scenes/shelf_open.txt - > "$sopen" 2>&1
if grep -qF "action 0 (2, " "$sopen"; then
    echo "ok    The shelf: the film that will load is the one in the camera"
else
    echo "FAIL  The shelf: it opened on the films loaded last, not on the film in the camera"
    fail=1
fi
rm -f "$sopen"

# A roll loaded outside the film OS while it runs: the shelf's entrance reads the camera's roll, and not
# the copy the film OS took when it opened.  The camera is given film 5 at 1200 ms, against the film 2
# that copy holds: on the build before the entrance read the roll, the shelf opened on film 2 and SET
# loaded it (#237).
sroll=out/cardtest-shelf-roll.log
FOS_CARD=out/cardp/ FOS_RECENT=0 "$sim" scenes/shelf_roll.txt - > "$sroll" 2>&1
if grep -qF "action 0 (5, " "$sroll"; then
    echo "ok    The shelf: a roll loaded outside it is the one that loads"
else
    echo "FAIL  The shelf: a roll loaded outside it is not the one that loads"
    fail=1
fi
rm -f "$sroll"

# The shelf entered again paints each label once.  INFO on the shelf says another length of roll and
# MENU leaves without loading it; the darkroom gives the labels up, so the shelf has them to paint
# when it is entered again, for the length it shows.  Painted before that length was said, they were
# painted for the one the shelf was left with and again in the first frame: the card read twice for
# each.  Three films loaded last make the whole shelf: 3 as it opens, 3 again for INFO, Home's own
# canister, and the 3 when the shelf is entered again (Home's is one of them, painted again for the
# shelf's length) are 10; painted twice, they were 12.
sagain=out/cardtest-shelf-again.log
FOS_CARD=out/cardp/ FOS_RECENT=0x030201 "$sim" scenes/shelf_again.txt - > "$sagain" 2>&1
if grep -qx "labels: 10 painted" "$sagain"; then
    echo "ok    The shelf: entered again, each label is painted once"
else
    echo "FAIL  The shelf: entered again, $(grep '^labels:' "$sagain" || echo 'no label was painted'), 10 expected"
    fail=1
fi
rm -f "$sagain"

# The shelf's canisters are sprites (fos_spr.c): drawn once, then copied. A sprite put back on the
# backdrop it was taken from must give the canister exactly as it was drawn, pixel for pixel.
make -s out/sprbench
sprb=out/cardtest-sprbench.log
FOS_CARD=out/cardp/ FOS_FONT=out/FOSFONT.BIN FOS_FILMS=out/FOSFILMS.BIN ./out/sprbench none 0 > "$sprb" 2>&1
if grep -q "^put == draw: yes$" "$sprb"; then
    echo "ok    The shelf: a canister's sprite is the canister as drawn"
else
    echo "FAIL  The shelf: a canister's sprite differs from the canister as drawn"
    fail=1
fi

# The canister on its way to the middle of the shelf is the middle's sprite put smaller
# (fos_spr_put_scaled). It must be that sprite's pixels picked row by row and column by column, at
# every size, with a light and without, and never a pixel outside the clip.
if grep -q "^scaled put == picked sprite: yes$" "$sprb"; then
    echo "ok    The shelf: a sprite put smaller or larger is the sprite, picked"
else
    echo "FAIL  The shelf: $(grep '^scaled put differs' "$sprb" | head -1 || echo 'the scaled put was not checked')"
    fail=1
fi
rm -f "$sprb"

# The starred films (TRASH on the shelf, FOS_NFAV at most, in the order starred).  Starring two and
# taking the second's star off again writes the pair of settings as it should; a sixth is refused and
# writes nothing; the shelf opens on FAVORITES when the film in hand is starred, goes along them in the
# order starred, and with the last star taken off there it is the film's own shelf, whose SET loads it.
fav=out/cardtest-fav.log
FOS_CARD=out/cardp/ FOS_RECENT=0x0a0603 "$sim" scenes/favorites.txt - > "$fav" 2>&1
if [ "$(grep -oE 'favorites 0x[0-9a-f]+ 0x[0-9a-f]+' "$fav" | tr '\n' ' ')" = "favorites 0x1 0x0 favorites 0x301 0x0 favorites 0x1 0x0 " ]; then
    echo "ok    Favorites: a star put on and taken off, in the order starred"
else
    echo "FAIL  Favorites: the stars were not kept as starred"; cat "$fav" | grep favorites; fail=1
fi
FOS_CARD=out/cardp/ FOS_FAV=0x05040302 FOS_FAV2=0x06 "$sim" scenes/favorites_full.txt - > "$fav" 2>&1
if ! grep -qF "favorites" "$fav"; then
    echo "ok    Favorites: a sixth star is refused"
else
    echo "FAIL  Favorites: a sixth star was written"; fail=1
fi
FOS_CARD=out/cardp/ FOS_RECENT=0 FOS_FAV=0x0203 "$sim" scenes/favorites_load.txt - > "$fav" 2>&1
if grep -qF "action 0 (1, " "$fav"; then
    echo "ok    Favorites: the shelf opens there, in the order starred"
else
    echo "FAIL  Favorites: the shelf did not open on the starred films"; fail=1
fi
FOS_CARD=out/cardp/ FOS_RECENT=0 FOS_FAV=0x0201 "$sim" scenes/favorites_shelf.txt - > "$fav" 2>&1
if grep -qF "favorites 0x0 0x0" "$fav" && grep -qF "action 0 (1, " "$fav"; then
    echo "ok    Favorites: the last star taken off there leaves the film's own shelf"
else
    echo "FAIL  Favorites: the last star taken off left the shelf wrong"; fail=1
fi
# A camera with no trash button (the EOS M: fos_star_hold).  DOWN held stars the film and the shelf
# stays; DOWN pressed is the next shelf once the button is let go, so the film starred there next is
# another one; held on the first again its star comes off.  And where the star is TRASH, DOWN held
# stars nothing.
FOS_STAR_HOLD=1 FOS_CARD=out/cardp/ FOS_RECENT=0x0a0603 "$sim" scenes/favorites_hold.txt - > "$fav" 2>&1
if [ "$(grep -oE 'favorites 0x[0-9a-f]+ 0x[0-9a-f]+' "$fav" | tr '\n' ' ')" = "favorites 0x1 0x0 favorites 0x601 0x0 favorites 0x6 0x0 " ]; then
    echo "ok    Favorites: with no trash button, DOWN held stars and DOWN pressed is the next shelf"
else
    echo "FAIL  Favorites: DOWN held did not star as it should"; cat "$fav" | grep favorites; fail=1
fi
FOS_CARD=out/cardp/ FOS_RECENT=0x0a0603 "$sim" scenes/favorites_hold.txt - > "$fav" 2>&1
if ! grep -qF "favorites" "$fav"; then
    echo "ok    Favorites: with a trash button, DOWN held stars nothing"
else
    echo "FAIL  Favorites: DOWN held starred a film on a camera with a trash button"; fail=1
fi
rm -f "$fav"

# Settings > Flash (Canon's Flash firing), where Magic Lantern can set it: under Film ISO, SET turns it
# off and on again.  Where it can't (the simulator without FOS_FLASH), the item isn't there, and the
# scenes that count their way down the list (lens_wrap and the others here) find what they did before.
flog=out/cardtest-flash.log
FOS_FLASH=1 FOS_CARD=out/cardp/ "$sim" scenes/flash.txt - > "$flog" 2>&1
if [ "$(grep -oE 'flash firing (on|off)' "$flog" | tr '\n' ' ')" = "flash firing off flash firing on " ]; then
    echo "ok    Flash: the Settings item turns Canon's Flash firing off and on"
else
    echo "FAIL  Flash: the Settings item did not set Canon's Flash firing"; grep -E 'flash' "$flog" || true; fail=1
fi
FOS_CARD=out/cardp/ "$sim" scenes/flash.txt - > "$flog" 2>&1
if ! grep -qF "flash firing" "$flog"; then
    echo "ok    Flash: no item where Magic Lantern can't set it"
else
    echo "FAIL  Flash: the item is there on a camera that can't set it"; fail=1
fi
rm -f "$flog"

# Manual lens: SET steps the f-stop up and goes round past f/22, the Aperture to the Widest aperture,
# the Widest aperture to f/0.95, as a choice's SET goes round; it stopped at f/22, and on a camera
# with SET alone there was no way back (#269). A Widest past the Aperture takes it along, and Left and
# Right stay at the ends. Each line is "aperture widest" as indexes into fos_fstops (0 f/0.95,
# 6 f/1.6, 10 f/2.8, 28 f/22): Aperture 10 to 28 and round to 6; Widest 7 to 28 with the Aperture
# along, round to 0; then Right at f/22, Left, SET to f/22 and round to 0, Left at 0.
lens=out/cardtest-lens.log
FOS_CARD=out/cardp/ "$sim" scenes/lens_wrap.txt - > "$lens" 2>&1
want=
for a in $(seq 11 28) 6; do want+="$a 6,"; done
for w in $(seq 7 28); do want+="$((w - 1)) $w,$w $w,"; done
want+="28 0,28 0,27 0,28 0,0 0,0 0,"
got=$(grep -oE 'lens: aperture -?[0-9]+ widest -?[0-9]+' "$lens" | sed 's/lens: aperture //; s/ widest / /' | tr '\n' ',' || :)
if [ "$got" = "$want" ]; then
    echo "ok    Manual lens: SET goes round past f/22, Left and Right stop at the ends"
else
    echo "FAIL  Manual lens: the aperture went"; echo "  got:  $got"; echo "  want: $want"; fail=1
fi
rm -f "$lens"

# The camera copies what it reads from the card out of an uncached buffer a word at a time
# (fos_wcopy.h, used by fork/src/filmroll.c): the same bytes as memcpy for every alignment of the
# destination and every length, nothing written outside it, nothing read past the source's last word.
make -s out/wcopytest
if ./out/wcopytest 2>&1 | grep -q "^wcopy == memcpy: yes$"; then
    echo "ok    Card reads: the copy in words gives what memcpy gives"
else
    echo "FAIL  Card reads: the copy in words differs from memcpy"
    fail=1
fi

# Arabic is drawn right to left, and a number or film name in it keeps its own order: the
# Home's "800T · 14 of 36" (a CineStill 800T roll) came out as "T · 14800" when "800" and "T" were turned apart.
make -s out/rtltest
if ./out/rtltest 2>&1 | grep -q "^rtl == unicode: yes$"; then
    echo "ok    Arabic: numbers and film names keep their order in a line read right to left"
else
    echo "FAIL  Arabic: a line read right to left is put in the wrong order"
    ./out/rtltest | grep "^rtl differs" | head -5
    fail=1
fi

# Canon's snprintf doesn't know a precision on %s ("%.8s", "%.*s"): on the camera it prints the
# format itself, and the darkroom's panel said ".*s" where a missing RAW's name should be (#244).
# The simulator's snprintf knows it, so only the sources can tell: none in what the camera builds
# (fos_copy cuts a string instead). Comment lines don't count.
prec=$(grep -nE '%-?[0-9]*\.(\*|[0-9]+)s' ../*.c ../*.h ../../fork/src/*.c ../../fork/src/*.h 2>/dev/null \
       | grep -vE '^[^:]+:[0-9]+:[[:space:]]*(\*|/\*|//)' || :)
if [ -z "$prec" ]; then
    echo "ok    The camera's code gives snprintf no precision on a string"
else
    echo "FAIL  A precision on a string, which Canon's snprintf prints as it is:"; echo "$prec"
    fail=1
fi

[ $fail = 0 ] && echo "cardtest: all passed${san:+, with ASan and UBSan}" || { echo "cardtest: failed (log: sim/$log)"; exit 1; }
