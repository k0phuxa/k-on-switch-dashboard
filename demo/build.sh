# Desktop build (macOS): per file, 4 jobs, only what has changed. sh demo/build.sh
cd "$(dirname "$0")/../src" || exit 1; P=../tools/venv/bin/python; [ -x $P ] && $P ../tools/pack.py --check   # just a warning: without a fresh pack the room shows old pictures
O=../demo/obj; mkdir -p $O; rm -f ../demo/room
export CF="-std=c++17 -Drand=keRand -Dsrand=keSrand -Werror=return-type -O2 $(pkg-config --cflags sdl2 | sed 's#/SDL2##') -I/opt/local/include"
F="main gfx girls life chibi media plat_mac plat_sys_mac prof touch ui things strings jpg lang"
cat > $O/one.sh <<'Q'
o=../demo/obj/$1.o; d=../demo/obj/$1.d; if [ -f $o ] && [ -f $d ]; then n=0; for q in $(sed 's/^[^:]*://;s/\\//g' $d); do [ "$q" -nt $o ] && { n=1; break; }; done; [ $n = 0 ] && exit 0; fi
rm -f $o; c++ $CF -MMD -MF $d -c $1.cpp -o $o
Q
echo $F | tr ' ' '\n' | xargs -P 4 -n 1 sh $O/one.sh 2>&1 | grep "error" | head -8
c++ $(for f in $F; do echo $O/$f.o; done) -o ../demo/room -framework OpenGL $(pkg-config --libs sdl2 libavformat libavcodec libswresample libswscale libavutil) 2>&1 | grep -E "error|undefined|no such" | head -5; [ -x ../demo/room ]
