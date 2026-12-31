set -e
make -C /ams/Atmosphere/libraries/libstratosphere -j6 > /ams/strat.log 2>&1 || { tail -5 /ams/strat.log; grep -m5 error /ams/strat.log; exit 1; }
find /ams/Atmosphere/libraries/libstratosphere -name '*.a' | xargs ls -la
