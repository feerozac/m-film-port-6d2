#!/bin/bash
# The fonts pack.py draws the languages' letters from, into the folder named (default: ./fonts-src):
#     bash getfonts.sh [folder]     then     python3 pack.py <folder>
# All SIL Open Font License 1.1, from Google Fonts' repository; each file is checked against the
# SHA-256 of the one the files in lang/pack were made from. They are not kept in this repository
# (50 MB); their licences are, in ../../lang/fonts.
set -e
DIR="${1:-fonts-src}"
BASE=https://raw.githubusercontent.com/google/fonts/main/ofl
mkdir -p "$DIR"
while read -r sum path; do
    name="$(basename "$path")"
    [ -f "$DIR/$name" ] || curl -fsSL --retry 3 -o "$DIR/$name" "$BASE/$(echo "$path" | sed 's/\[/%5B/g; s/\]/%5D/g')"
    echo "$sum  $DIR/$name" | sha256sum -c - >/dev/null || { echo "$name is not the file expected (Google Fonts has a newer one?)"; exit 1; }
    echo "ok  $name"
done <<'LIST'
6a42451be692eba473c639f4bcdc6c6d9160a3d632319a64287e3ed1fae15d6b prompt/Prompt-Medium.ttf
3285c9e6a4ebc480a6476a1a26b44d6eb0f9874025fa96e42afd52172b7f02b9 prompt/Prompt-SemiBold.ttf
a3e1019b8867e21b75d26a7b59d4eb2c81d1acf6b69b9ae6cedca269fb68e291 sofiasans/SofiaSans[wght].ttf
3282c4e1a09d14e91c5fdb10aadee93048d017fa00f857f43fdcc29c989221fd sofiasanscondensed/SofiaSansCondensed[wght].ttf
63111b5b2e074dd48cc67692e0a2726d86ee94c1c37fe8598257b7b4e87e869e notosansarabic/NotoSansArabic[wdth,wght].ttf
c2f3b4d463500a2ddcd3849cded1fceeb9fd6d1c32e6cbecd568453ba50fc68f notosansjp/NotoSansJP[wght].ttf
a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da notosanssc/NotoSansSC[wght].ttf
864727d210d54f2537bbe23b3a839436c3992af72de9322af5270897246bd44f notosanstc/NotoSansTC[wght].ttf
194018e6b2b293a7964f037b25c0249ce1418bc9ab3c971060a03aa57861e252 notosanskr/NotoSansKR[wght].ttf
LIST
