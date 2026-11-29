import struct
import sys
from pathlib import Path

RECOVERY_FILES = (
    "KimDeck/system/kimdeck.previous",
    "KimDeck/backups/kimdeck.manual",
)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def validate_engine(path):

    require(
        path.is_file() and not path.is_symlink(),
        "Invalid executable file: " + str(path)
    )

    require(
        52 <= path.stat().st_size <= 4194304,
        "Invalid executable size: " + str(path)
    )

    data = path.read_bytes()

    require(
        data[:8] == b"\x7fELF\x01\x01\x01\x61",
        "Invalid legacy ARM ELF header: " + str(path)
    )

    require(
        struct.unpack_from("<HH", data, 16) == (2, 40),
        "Not an ARM executable: " + str(path)
    )

    require(
        struct.unpack_from("<I", data, 36)[0] == 2,
        "Incorrect legacy ELF flags: " + str(path)
    )

    phoff = struct.unpack_from("<I", data, 28)[0]

    phsize, phnum = struct.unpack_from(
        "<HH", data, 42
    )

    require(
        phsize == 32 and phnum > 0,
        "Invalid program headers: " + str(path)
    )

    require(
        phoff >= 52
        and phoff + phsize * phnum <= len(data),
        "Truncated program headers: " + str(path)
    )

    loads = 0

    for i in range(phnum):

        fields = struct.unpack_from(
            "<8I", data, phoff + i * phsize
        )

        ptype, offset, _, _, filesz, memsz, _, _ = fields

        require(
            ptype not in (2, 3),
            "Unexpected dynamic dependency: " + str(path)
        )

        if ptype == 1:

            loads += 1

            require(
                offset + filesz <= len(data),
                "Truncated loadable segment: " + str(path)
            )

            require(
                filesz <= memsz,
                "Invalid segment size: " + str(path)
            )

    require(loads > 0, "No loadable segments: " + str(path))

    print("ARM ELF PASS:", path)


def verify_recovery(target, digest):

    for name in RECOVERY_FILES:

        path = target / name

        validate_engine(path)

        print("SHA256:", digest(path))

    print("RECOVERY EXECUTABLE STRUCTURE VERIFIED")
    print("Compare hashes with known-good copies for integrity.")


if __name__ == "__main__":

    try:

        for name in sys.argv[1:]:
            validate_engine(Path(name))

    except (RuntimeError, OSError, struct.error) as exc:

        raise SystemExit(str(exc))
