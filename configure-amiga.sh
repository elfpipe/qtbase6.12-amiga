export PKG_CONFIG_PATH="/opt/ppc-amigaos/ppc-amigaos/SDK/local/clib4/lib/pkgconfig:/opt/ppc-amigaos/ppc-amigaos/SDK/clib4/lib/pkgconfig"
sudo ln -s /opt/ppc-amigaos/ppc-amigaos /usr/ppc-amigaos
sudo ln -s /opt/ppc-amigaos/ppc-amigaos/SDK /SDK
sudo ln -s /opt/ppc-amigaos/ppc-amigaos /opt/ppc-amigaos/ppc-amigaos/SDK/usr
cmake \
-G "Unix Makefiles" \
-DCMAKE_TOOLCHAIN_FILE="/home/elfpipe2/code/qt6.12/qtbase6.12-amiga/cmake/platforms/Platform/toolchain-amigaos4-clib4.cmake" \
-DCMAKE_MAKE_PROGRAM=/usr/bin/make \
-DCMAKE_INSTALL_PREFIX="/qt6-amiga" \
-DQT_INSTALL_PREFIX="/qt6-amiga" \
-DCMAKE_SKIP_RPATH=ON \
-DCMAKE_SKIP_BUILD_RPATH=ON \
-DCMAKE_SKIP_INSTALL_RPATH=ON \
-DQT_DISABLE_RPATH=ON \
-DFEATURE_rpath=OFF \
-DFEATURE_relocatable=OFF \
-DQT_HOST_PATH="/usr/local/Qt-6.12.1" \
-DQT_QMAKE_TARGET_MKSPEC=amiga-g++ \
-DUNIX=1 -DAMIGA=1 \
-DFEATURE_stack_protector=OFF \
-DFEATURE_system_zlib=OFF \
-DFEATURE_system_harfbuzz=OFF \
-DFEATURE_system_freetype=OFF \
-DQT_FEATURE_dlopen=ON \
-DQT_FEATURE_thread=ON \
-DQT_FEATURE_network=ON \
-DQT_FEATURE_ssl=ON \
-DINSTALL_QMLDIR=qml \
-DQT_FEATURE_openssl=ON \
-DQT_FEATURE_openssl_linked=OFF \
-DQT_FEATURE_library=ON \
-DQT_FEATURE_concurrent=ON \
-DQT_FEATURE_sql=ON \
-DQT_FEATURE_future=ON \
-DQT_FEATURE_process=ON \
-DQT_FEATURE_processenvironment=ON \
-DQT_FEATURE_systemsemaphore=ON \
-DQT_FEATURE_brotli=ON \
-DQT_FEATURE_icu=ON \
-DQT_FEATURE_libudev=OFF \
-DQT_FEATURE_evdev=OFF \
-DQT_FEATURE_pcre2=ON \
-DQT_FEATURE_system_pcre2=ON \
-DQT_FEATURE_sql_odbc=OFF \
-DQT_FEATURE_system_sqlite=OFF \
-DQT_FEATURE_qml_debug=OFF \
-DFEATURE_accessibility_atspi_bridge=OFF \
-DFEATURE_journald=OFF \
-DFEATURE_dbus=OFF \
-DFEATURE_glib=OFF \
-DFEATURE_fontconfig=OFF \
-DFEATURE_xcb=OFF \
-DFEATURE_xkbcommon=OFF \
-DFEATURE_wayland=OFF \
-DOPENGL_INCLUDE_DIR="/opt/ppc-amigaos/ppc-amigaos/SDK/local/common/include" \
-DOPENGL_gl_LIBRARY="/opt/ppc-amigaos/ppc-amigaos/SDK/local/common/lib/libGL.a" \
-DBUILD_SHARED_LIBS=ON \
-DQT_BUILD_EXAMPLES=ON \
-DQT_BUILD_TOOLS_WHEN_CROSSCOMPILING=OFF \
-DINSTALL_QMLDIR=/qt6-amiga/qml \
..

# -Wl,--verbose