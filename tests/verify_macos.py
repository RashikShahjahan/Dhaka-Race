#!/usr/bin/env python3
"""Check Dhaka Drive's universal macOS export with the Python standard library.

Run python3 tests/verify_macos.py path/to/DhakaDrive-macOS.zip on any host.
These structural checks cannot establish publisher identity, notarization,
Gatekeeper approval or native launch behavior.
"""
import argparse
import hashlib
import plistlib
import struct
import zipfile

ARCH = {0x01000007: "x86_64", 0x0100000C: "arm64"}
HASH = {1: hashlib.sha1, 2: hashlib.sha256, 4: hashlib.sha384}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify_slice(data, cpu, info, resources):
    magic, actual_cpu, _, _, count = struct.unpack_from("<5I", data)
    require(magic == 0xFEEDFACF and cpu == actual_cpu, "Invalid CPU type")
    pos = 32
    for _ in range(count):
        cmd, size = struct.unpack_from("<II", data, pos)
        if cmd == 0x1D:  # LC_CODE_SIGNATURE
            offset, length = struct.unpack_from("<II", data, pos + 8)
            break
        pos += size
    else:
        raise ValueError("Missing LC_CODE_SIGNATURE")

    signature = data[offset:offset + length]
    magic, _, count = struct.unpack_from(">III", signature)
    require(magic == 0xFADE0CC0, "Missing embedded signature")
    checked = 0
    # Godot can store multiple code directories with the same slot number.
    for i in range(count):
        slot, cd = struct.unpack_from(">II", signature, 12 + 8 * i)
        if slot != 0 and not 0x1000 <= slot < 0x1006:
            continue
        header = struct.unpack_from(">9I4B", signature, cd)
        magic, _, _, flags, hptr, _, special, n, limit, size, typ, _, pg = header
        require(magic == 0xFADE0C02 and flags & 2, "Expected an ad-hoc code directory")
        require(limit == offset, "Signature does not cover the entire executable")
        require(typ in HASH and size == HASH[typ]().digest_size, "Invalid digest format")
        require(9 <= pg <= 20 and n == (limit + (1 << pg) - 1) >> pg, "Invalid page count")
        base = cd + hptr
        for j in range(n):
            page = data[j << pg:min((j + 1) << pg, limit)]
            start = base + j * size
            require(HASH[typ](page).digest() == signature[start:start + size],
                    f"Page {j} digest mismatch in {ARCH[cpu]}")
        if info is not None:
            require(special >= 3, "Missing application signature slots")
            for j, blob in [(1, info), (3, resources)]:
                start = base - j * size
                require(HASH[typ](blob).digest() == signature[start:start + size],
                        f"Application signature mismatch in slot {j}")
        checked += 1
        print(f"  {ARCH[cpu]} passed {n} {HASH[typ]().name} page checks")
    require(checked, "Missing code directory")


def verify_binary(binary, info=None, resources=None):
    magic, count = struct.unpack_from(">II", binary)
    require(magic == 0xCAFEBABE and count == 2, "Expected a universal Mach-O binary")
    found = set()
    for i in range(count):
        cpu, _, offset, size, align = struct.unpack_from(">5I", binary, 8 + i * 20)
        require(cpu in ARCH and cpu not in found, "Expected both Intel and Apple Silicon")
        require(align < 32 and offset % (1 << align) == 0, "Unaligned CPU slice")
        require(offset + size <= len(binary), "Truncated CPU slice")
        found.add(cpu)
        verify_slice(memoryview(binary)[offset:offset + size], cpu, info, resources)


def verify(path):
    print(path)
    with zipfile.ZipFile(path) as z:
        require(z.testzip() is None, "ZIP CRC failure")
        matches = [name for name in z.namelist()
                   if name.endswith("Dhaka Drive.app/Contents/Info.plist")]
        require(len(matches) == 1, "Expected one Dhaka Drive app")
        prefix = matches[0][:-len("Info.plist")]
        info = z.read(matches[0])
        plist = plistlib.loads(info)
        require(plist["CFBundleIdentifier"] == "games.dhakadrive.desktop", "Wrong bundle ID")
        require(plist["CFBundleExecutable"] == "Dhaka Drive", "Wrong executable name")
        program = prefix + "MacOS/Dhaka Drive"
        require((z.getinfo(program).external_attr >> 16) & 0o111, "Executable bit missing")
        seal = z.read(prefix + "_CodeSignature/CodeResources")
        contents = plistlib.loads(seal)["files2"]
        require("hash2" in contents.get("Resources/Dhaka Drive.pck", {}), "Missing game pack seal")
        for name, record in contents.items():
            if "hash2" in record:
                require(hashlib.sha256(z.read(prefix + name)).digest() == record["hash2"],
                        f"Invalid resource digest for {name}")
        print(f"  Checked {len(contents)} bundled resources")
        verify_binary(z.read(program), info, seal)
        for name in z.namelist():
            if name.endswith(".dylib"):
                verify_binary(z.read(name))
        print("Structure, resources and ad-hoc hashes passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", nargs="+", metavar="ZIP")
    for filename in parser.parse_args().archives:
        verify(filename)
