#!/bin/sh
# Films of the discs as WebM, which every browser plays: build/films/<name>.webm. The card films have no sound.
#   sh tools/convert-films.sh
# A film that is there already stays. FFMPEG: another ffmpeg, with libvpx and libopus.
set -e
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p build/films
convert() { # from, to
    [ -s "build/films/$2.webm" ] || {
        ${FFMPEG:-ffmpeg} -nostdin -v error -y -i "$root/$1" -vf setsar=1 -c:v libvpx-vp9 -crf 24 -b:v 0 -deadline good -cpu-used 2 \
            -threads 4 -g 250 -c:a libopus -b:a 128k "$root/build/films/$2.part.webm"
        mv "build/films/$2.part.webm" "build/films/$2.webm"
    }
}
convert work/discs/nl2x/data/intro1.mpg intro-nl &
convert work/discs/enx/intro/intro1.mpg intro-en &
convert work/discs/dex/data/intro1.mpg intro-de &
for film in hippie oudjes sjaak sjonnie smaksie; do convert "work/files/nl/menu/$film.avi" "$film"; done
wait
ls -l build/films
