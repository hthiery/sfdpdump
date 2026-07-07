# SFDPdump

- decodes SFDP data (Serial Flash Discoverable Parameters) defined in the JESD216 protocol.
- written in C
- Makefile support
- read a raw dump of a SFDP
- read SFDP data from debug fs
- output human readable data
- output json format

## Build

```
make
```

## Usage

```
Usage: ./sfdpdump [OPTIONS] [FILE]

Decode SFDP (Serial Flash Discoverable Parameters, JESD216) data.

  FILE                   raw SFDP dump to read (same as -f FILE); use '-' for stdin

Options:
  -f, --file FILE        read a raw SFDP dump from FILE
  -d, --debugfs[=NAME]   read SFDP data from a debugfs/sysfs source;
                         selects NAME if there are several, or the
                         only one found if NAME is omitted
  -l, --list             list available debugfs/sysfs SFDP sources and exit
  -j, --json             output JSON instead of human-readable text
  -o, --output FILE      write output to FILE instead of stdout
  -h, --help             show this help and exit
  -V, --version          show version and exit
```

Examples:

```
# decode a raw SFDP binary dump
./sfdpdump dump.bin

# decode as JSON
./sfdpdump -j dump.bin > dump.json

# list flash chips exposing SFDP via the kernel, then decode one
./sfdpdump --list
./sfdpdump --debugfs=spi0.0
```

The `--debugfs` source looks under:
- `/sys/kernel/debug/spi-nor/*/sfdp` (debugfs, if exposed by the kernel)
- `/sys/bus/spi/devices/*/spi-nor/sfdp` (sysfs binary attribute, Linux 5.14+)

## Supported tables

Full field-level decoding of the Basic Flash Parameter Table (id `0xff00`,
DWORDs 1-20, JESD216 rev B/C/D), the Sector Map Parameter Table (id
`0xff81`), and Macronix's vendor-specific Parameter Table (id `0xffc2`,
voltage range, reset/hold pins, deep power down, suspend/resume,
wrap-around read, block lock/OTP — layout confirmed against Macronix's
AN-114 app note and the MX25L8006E datasheet). Other parameter tables
(4-Byte Address Instruction Table, xSPI Profile, etc.) are listed and
dumped as raw DWORDs.

Every parameter table is classified as JEDEC-standard or vendor-specific;
for vendor tables, the manufacturer is identified where recognized (see
`src/sfdp_vendor.c` for the list and the caveats around how that ID scheme
actually works — it's not a strict arithmetic rule).
