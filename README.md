# Chordec

> [!NOTE]
> This is unfinished project, and will release soon 😁

A program to detect any chords on music


## Build Information

- Using cmake : 

    - For testing
    ```bash
    mkdir build && cd build
    cmake .. -DBUILD_TESTS=ON
    cmake --build .
    ctest # Running tests
    ```

    - For main
    ```bash
    mkdir build && cd build
    cmake .. -DBUILD_MAIN=ON
    cmake --build .
    ```

    - With shared libraries
    ```bash
    mkdir build && cd build
    cmake .. -DBUILD_SHARED_LIBS=ON -DBUILD_MAIN=ON
    cmake --build .
    ```

    - Using experimental
    ```bash
    mkdir build
    cmake . -B build -DBUILD_EXPERIMENTAL=ON -DBUILD_MAIN=ON
    cmake --build build
    ```
    Experimental still needs main or test version!