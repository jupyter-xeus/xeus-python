#!/bin/bash
set -eux

# remove all the fake pythons
rm -f $PREFIX/bin/python*

export CMAKE_PREFIX_PATH=$PREFIX
export CMAKE_SYSTEM_PREFIX_PATH=$PREFIX

# libpython and the static libraries it needs. The C libraries of
# _sqlite3 / _ssl / _lzma only if the host environment has them (a python
# with these modules as side modules does not bring them).
STATIC=$PREFIX/lib/python$PY_VER/static
PYTHON_LIBRARIES="$PREFIX/lib/libpython$PY_VER.a"
for lib in \
    $PREFIX/lib/libbz2.a $PREFIX/lib/libz.a $PREFIX/lib/libffi.a $PREFIX/lib/libzstd.a \
    $PREFIX/lib/libsqlite3.a $PREFIX/lib/libssl.a $PREFIX/lib/libcrypto.a $PREFIX/lib/liblzma.a \
    $STATIC/libexpat.a $STATIC/libmpdec.a \
    $STATIC/libHacl_Hash_BLAKE2.a $STATIC/libHacl_Hash_MD5.a $STATIC/libHacl_Hash_SHA1.a \
    $STATIC/libHacl_Hash_SHA2.a $STATIC/libHacl_Hash_SHA3.a
do
    if [ -f $lib ]; then
        PYTHON_LIBRARIES="$PYTHON_LIBRARIES;$lib"
    fi
done

# the emscripten activation makes `cmake` wrap `emcmake cmake`,
# so build and install go through ninja directly
cmake ${CMAKE_ARGS} -S . -B build_wasm -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=$PREFIX \
    -DCMAKE_INSTALL_PREFIX=$PREFIX \
    -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ON \
    -DPYTHON_LIBRARIES="$PYTHON_LIBRARIES" \
    -DPYBIND11_PYTHON_VERSION=$PY_VER

ninja -C build_wasm install

# the raw kernel is not built for wasm
rm -rf $PREFIX/share/jupyter/kernels/xpython-raw/
