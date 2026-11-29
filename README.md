<!-- Title-->
<p align="center">
  <h1 align="center">TFTP linux agent</h1>
</p>

> **tftp-agent** is based on [sai-sv/tftp](https://github.com/sai-sv/tftp) (tftp get and put requests via dgram socket).

## ℹ️ Brief
  This tool implements client functionality in a client-server application. 
  Any TFTP server can act as server side of the application.
## ✨ Key features
- receive packed commands (as files) from tftp server
- execute commands on client
- send packed results back to tftp server

## 📦 Dependencies
openssl >= 3.0.0
zlib >= 1.3.2

### System packages for coverage
```bash
apt install -y build-essential lcov genhtml \
    libtimedate-perl libcapture-tiny-perl libdatetime-perl libjson-xs-perl
```

#### If your lcov version < 2.0
```bash
cd /tmp
wget https://github.com/linux-test-project/lcov/releases/download/v2.3.1/lcov-2.3.1.tar.gz
tar xfz lcov-2.3.1.tar.gz
cd lcov-2.3.1
sudo make install
```

## 🔨 Build
*Make sure that your conan profile contains Debug build type*
```bash
mkdir build && cd build
conan install ..  --build=missing
cmake --preset conan-debug  .. 
OR
cmake --preset conan-debug  .. -DENABLE_COVERAGE=ON
cd Debug && make
```

## 🚀 How to use 
1. choose any tftd server (e.g. tftpd-hpa)
2. build and install Agent on some linux-based client
3. prepare some tasks with PackerUtil
4. place tasks as files on tftd server 
4. run Agent
5. unpack results that have arrived on tftd server 

## 🧰 Utilities
The project ships with two helper utilities for preparing tasks and inspecting results locally.

### 📦 PackerUtil
Packs (compresses + encrypts) a local command file into a format the agent can consume.

```bash
./src/PackerUtil --key <key> --input <file> --output <file> [options]
 
Required:
  --key <key>            Encryption key (same as agent's key)
  --input <file>         Local file with command to pack (some shell command, like `dir /etc`)
  --output <file>        Write packed data to this file

Options:
  --verify               Verify round-trip after packing
  --help                 Show this help

Example:
./src/PackerUtil --key mykey123 --input task.txt --output task.packed --verify
```
### 📂 UnpackerUtil
Unpacks (decrypts + decompresses) a packed file — useful for inspecting agent results or debugging.

```bash
./src/UnpackerUtil --key <key> --input <file> --output <file> [options]

Required:
  --key <key>            Encryption key (same as agent's key)
  --input <file>         Packed file to unpack
  --output <file>        Write unpacked data to this file

Options:
  --verify               Verify round-trip (pack(unpack(input)) == input)
  --help                 Show this help

Example:
./src/UnpackerUtil --key mykey123 --input result.packed --output result.txt --verify
```

*Note: Both utilities must use the same --key as the agent, otherwise unpacking will fail (empty or corrupted output).*


## 📊 Coverage report
```bash
cd Debug && make coverage
```

### 📝 TODO: 
 - add Inctance id for output name
 - check for same commands [?]
~ add doxygen doc-strings

~ refactor according GStyle and CppGuide
- add const to some methods
- check arguments
- add UdpSocket statuses (?)
- m_received_block_id processing ?
- run clang-tidy
- add json-config

