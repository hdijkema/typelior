# Dependency build commands used for the experiment

Run each operation separately; these are setup commands, not automatic downloads
inside CMake. A pinned clone can be archived for later offline rebuilds.

```powershell
git clone --depth 1 --branch 15.2.0 https://github.com/harfbuzz/harfbuzz.git C:/devel/dependencies/harfbuzz-15.2.0
git clone --depth 1 --branch VER-2-15-0 https://github.com/freetype/freetype.git C:/devel/dependencies/freetype-2.15.0

cmake -S C:/devel/dependencies/freetype-2.15.0 -B C:/devel/dependencies/freetype-2.15.0/build -G "Visual Studio 17 2022" -A x64 -DBUILD_SHARED_LIBS=OFF -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_HVF=ON -DCMAKE_INSTALL_PREFIX=C:/devel/dependencies/freetype-2.15.0/install
cmake --build C:/devel/dependencies/freetype-2.15.0/build --config Release --parallel 4
cmake --install C:/devel/dependencies/freetype-2.15.0/build --config Release

cmake -S C:/devel/dependencies/harfbuzz-15.2.0 -B C:/devel/dependencies/harfbuzz-15.2.0/build -G "Visual Studio 17 2022" -A x64 -DBUILD_SHARED_LIBS=OFF -DHB_BUILD_SUBSET=OFF -DHB_BUILD_RASTER=OFF -DHB_BUILD_VECTOR=OFF -DHB_BUILD_GPU=OFF -DHB_HAVE_FREETYPE=OFF -DHB_HAVE_GLIB=OFF -DHB_HAVE_ICU=OFF -DHB_BUILD_UTILS=OFF -DCMAKE_INSTALL_INCLUDEDIR=include -DCMAKE_INSTALL_PREFIX=C:/devel/dependencies/harfbuzz-15.2.0/install
cmake --build C:/devel/dependencies/harfbuzz-15.2.0/build --config Release --parallel 4
cmake --install C:/devel/dependencies/harfbuzz-15.2.0/build --config Release
```

Confirm checkout commits against source-manifest.json before treating a rebuilt
SDK as the same experiment. The normal application/core package has no implicit
dependency on these local paths or on these optional proof targets.
