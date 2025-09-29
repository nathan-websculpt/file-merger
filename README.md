### Note: only tested on Fedora 42

## Description

A C++ GUI (GTK4) application for linux that allows you to select multiple files from different directories and merge them into a single file (separated by filename comments).

##### Features

- Select multiple files from different directories in separate selection sessions
- Files are merged in the order they were selected
- Simple GTK4 interface

##### Dependencies

```bash

sudo dnf install gtkmm4.0-devel cmake gcc-c++
```

#### Building the Application

##### Step 1: Create Build Directory

```bash

mkdir build
cd build
```

##### Step 2: Configure with CMake

```bash

cmake ..
```

##### Step 3: Compile the Application

```bash

make
```

#### Running the Application

*From Build Directory*

```bash

./file_merger
```

*From anywhere*

```bash

sudo cp file_merger /usr/local/bin/
```

Then you can run from anywhere with:

```bash

file_merger
```