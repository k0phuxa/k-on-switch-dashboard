set -e
A=/ams/Atmosphere/libraries; mkdir -p /opt/devkitpro/AtmosphereLibs/{include,lib}; cp -r $A/libstratosphere/include/. $A/libvapours/include/. /opt/devkitpro/AtmosphereLibs/include/
find $A/libstratosphere -name '*.a' -exec cp {} /opt/devkitpro/AtmosphereLibs/lib/ \;
cd /ams/sl/projects/sSystem; sed -i 's/ -DSL_LIBNX_MASTER//' Makefile; rm -rf build; make -j6 LIBNX=/opt/devkitpro/libnx ATMOSPHERE_DIR=/ams/Atmosphere 2>&1 | grep -E "error|undefined|Error|installed" | head -20
ls -la /ams/sl/SdOut/atmosphere/contents/0100000000001000/exefs/
