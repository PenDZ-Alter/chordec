# Chordec

> [!NOTE]
> This is unfinished project, and will release soon 😁

A program to detect any chords on music


## Build Information

> [!NOTE]
> For now, only `cmake` is supported as build system

Build main application : 

```bash
mkdir build
cmake . -B build -DBUILD_EXPERIMENTAL=ON -DBUILD_MAIN=ON
cmake --build build
```

Notice that have experimental build, this is allow to use CQT and FFT features on main application, also you can build shared libs like this below : 

```bash
cmake . -B build -DBUILD_SHARED_LIBS=ON -DBUILD_EXPERIMENTAL=ON -DBUILD_MAIN=ON
```

For testing : 

```bash
mkdir build
cmake . -B build -DBUILD_SHARED_LIBS=ON -DBUILD_EXPERIMENTAL=ON -DBUILD_TEST=ON
cmake --build build
```

to test it : 
```bash
ctest --test-dir build
```

Experimental is for CQT and FFT. But, if experimental build is off, it'll only test FFT only.

## Special Thanks
- [mackron/dr_libs](https://github.com/mackron/dr_libs) : For decoding FLAC, WAV, and MP3