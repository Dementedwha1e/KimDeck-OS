#!/usr/bin/env python3

import argparse
import hashlib
import json
import os
import re
import shutil
import stat
import subprocess
import tempfile
from pathlib import Path

from bootstrap_engine import validate_engine, verify_recovery

from bootstrap_update import (
    update_installation, verify_core
)

from bootstrap_repair import repair_installation

from bootstrap_restore import restore_backup

from bootstrap_backup import (
    create_backup, verify_backup
)


FILES = {
    "A254/c0pyme",
    "KimDeck/system/kimdeck",
    "KimDeck/system/kimdeck.previous",
    "KimDeck/system/supervisor.sh",
    "KimDeck/backups/kimdeck.manual",
}

DIRS = {
    "A254",
    "KimDeck",
    "KimDeck/system",
    "KimDeck/backups",
    "KimDeck/apps",
    "KimDeck/games",
    "KimDeck/saves",
    "KimDeck/updates",
    "Documents",
    "Documents/Books",
    "Documents/Notes",
}

STABLE_HASH = (
    "5a8e7ac8817bc170de3e99005eee9bd2b"
    "be56444e3e262a0fcc4937d64b4649b"
)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def run_json(*args):
    result = subprocess.run(
        args, check=True,
        capture_output=True, text=True
    )
    return json.loads(result.stdout)


def digest(path):
    h = hashlib.sha256()

    with path.open("rb") as f:
        for block in iter(
            lambda: f.read(65536), b""
        ):
            h.update(block)

    return h.hexdigest()


def read_manifest(package):
    manifest = {}

    for line in (
        package / "SHA256SUMS"
    ).read_text().splitlines():

        match = re.fullmatch(
            r"([0-9a-f]{64})  \./(.+)",
            line
        )

        require(match, "Invalid checksum manifest")

        checksum, name = match.groups()

        require(name in FILES,
                "Unexpected manifest path: " + name)

        require(name not in manifest,
                "Duplicate manifest entry: " + name)

        manifest[name] = checksum

    require(set(manifest) == FILES,
            "Incomplete package manifest")

    require(
        manifest["KimDeck/system/kimdeck.previous"]
        == STABLE_HASH,
        "Incorrect recovery baseline"
    )

    require(
        manifest["KimDeck/backups/kimdeck.manual"]
        == STABLE_HASH,
        "Incorrect manual recovery baseline"
    )

    return manifest


def verify_tree(root, manifest, strict=False, stage=None):

    require(
        root.is_dir() and not root.is_symlink(),
        "Installation directory missing or invalid"
    )

    for name in sorted(DIRS):
        p = root / name

        require(
            p.is_dir() and not p.is_symlink(),
            "Directory missing or invalid: " + name
        )

    for name, checksum in sorted(manifest.items()):
        p = root / name

        require(
            p.is_file() and not p.is_symlink(),
            "File missing or invalid: " + name
        )

        require(
            digest(p) == checksum,
            "Checksum mismatch: " + name
        )

        print("PASS:", name)

    if strict:
        actual = set()

        for p in root.rglob("*"):
            require(
                not p.is_symlink(),
                "Symbolic links are not allowed"
            )

            actual.add(
                p.relative_to(root).as_posix()
            )

        expected = FILES | DIRS

        if stage is not None:

            require(
                stage.parent == root
                and stage.is_dir()
                and not stage.is_symlink()
                and not any(stage.iterdir()),
                "Invalid final staging directory"
            )

            expected = expected | {stage.name}

        require(
            actual == expected,
            "Unexpected or missing package contents"
        )


def verify_package(package):
    require(
        (package / "SHA256SUMS").is_file()
        and not (package / "SHA256SUMS").is_symlink(),
        "Invalid package manifest"
    )

    manifest = read_manifest(package)

    verify_tree(
        package / "sd-root",
        manifest,
        strict=True
    )

    for name in (
        "KimDeck/system/kimdeck",
        "KimDeck/system/kimdeck.previous",
        "KimDeck/backups/kimdeck.manual"
    ):
        validate_engine(package / "sd-root" / name)

    print("PACKAGE VERIFIED")

    return manifest


def inspect_target(target):

    require(
        Path("/media") in target.parents
        or Path("/run/media") in target.parents,
        "Expected a removable-media mount path"
    )

    data = run_json(
        "findmnt", "--json",
        "--mountpoint", str(target),
        "--submounts",
        "--output", "SOURCE,TARGET,FSTYPE,OPTIONS,FSROOT"
    )

    mounts = data["filesystems"]

    require(len(mounts) == 1,
            "Ambiguous mount")

    mount = mounts[0]

    require(
        not mount.get("children"),
        "Nested mounts are not allowed"
    )

    require(
        mount["fsroot"] == "/",
        "Expected filesystem root mount"
    )

    require(
        Path(mount["target"]).resolve() == target,
        "Target is not an exact mount point"
    )

    require(
        mount["fstype"] == "vfat",
        "Target must use FAT"
    )

    require(
        "rw" in mount["options"].split(","),
        "Target is read-only"
    )

    device = Path(mount["source"])

    require(
        stat.S_ISBLK(device.stat().st_mode),
        "Target is not a block device"
    )

    info = run_json(
        "lsblk", "--json", "--bytes",
        "--nodeps",
        "--output",
        "PATH,TYPE,RM,TRAN,FSTYPE,FSVER,PKNAME,SIZE,UUID,PARTUUID",
        str(device)
    )["blockdevices"][0]

    require(info["type"] == "part",
            "Expected a disk partition")

    require(
        info["fstype"] == "vfat"
        and info["fsver"] == "FAT32",
        "Expected FAT32 partition"
    )

    require(info["pkname"],
            "Unable to identify parent disk")

    parent = run_json(
        "lsblk", "--json", "--nodeps",
        "--output", "PATH,RM,TRAN",
        "/dev/" + info["pkname"]
    )["blockdevices"][0]

    removable = str(parent["rm"]).lower() in (
        "1", "true"
    )

    require(
        removable or parent["tran"] == "usb",
        "Target is not recognized as removable or USB"
    )

    return {
        "device": str(device),
        "parent": parent["path"],
        "size": info["size"],
        "mount": str(target),
        "uuid": info.get("uuid"),
        "partuuid": info.get("partuuid"),
        "identity": (
            target.stat().st_dev,
            device.stat().st_rdev
        ),
    }


def check_empty(target):
    require(
        not any(target.iterdir()),
        "Target is not empty. Existing files preserved."
    )


def show_target(info):
    print("Device:", info["device"])
    print("Parent:", info["parent"])
    print("Mount:", info["mount"])
    print("Capacity:", info["size"], "bytes")
    print("Filesystem: FAT32")


def check_space(package, target):
    payload = sum(
        (package / "sd-root" / name).stat().st_size
        for name in FILES
    )

    require(
        shutil.disk_usage(target).free
        >= payload + 1048576,
        "Insufficient free space"
    )


def flush(target):
    subprocess.run(
        ["sync", "-f", str(target)],
        check=True
    )


def install(package, target, manifest, info):

    check_empty(target)
    check_space(package, target)

    show_target(info)

    expected = "INSTALL " + info["device"]

    print()
    print("Fresh installation only.")
    print("No formatting will be performed.")
    print("Type exactly:", expected)

    require(
        input("> ") == expected,
        "Installation cancelled"
    )

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    check_empty(target)

    stage = Path(tempfile.mkdtemp(
        prefix=".kimdeck-install-",
        dir=target
    ))

    print("Staging:", stage)

    for name in ("KimDeck", "Documents", "A254"):

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        shutil.copytree(
            package / "sd-root" / name,
            stage / name
        )

    print("Verifying staged installation")

    verify_tree(stage, manifest, strict=True)

    flush(target)

    # Publish the startup hook last.

    for name in ("KimDeck", "Documents", "A254"):

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        require(
            not (target / name).exists(),
            "Destination appeared during installation"
        )

        os.rename(
            stage / name,
            target / name
        )

        flush(target)

    verify_tree(
        target, manifest, strict=True, stage=stage
    )

    flush(target)

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    stage.rmdir()

    flush(target)

    print()
    print("INSTALLATION SUCCESSFUL")
    print("Safely unmount and check the SD card.")
    print("Verify again after reconnecting.")


def main():

    parser = argparse.ArgumentParser(
        description="KimDeck Bootstrap"
    )

    parser.add_argument(
        "command",
        choices=[
            "verify-package",
            "plan",
            "install",
            "verify",
            "backup",
            "verify-backup",
            "restore",
            "repair",
            "update",
            "verify-core",
            "verify-recovery"
        ]
    )

    parser.add_argument("package")

    parser.add_argument(
        "target",
        nargs="?"
    )

    parser.add_argument("--output")
    parser.add_argument("--from-package")

    args = parser.parse_args()

    if args.command == "backup":

        target = Path(
            args.target or args.package
        ).expanduser().resolve(strict=True)

        info = inspect_target(target)

        require(
            args.output,
            "Backup output directory required"
        )

        create_backup(
            target,
            Path(args.output).expanduser(),
            info,
            digest,
            inspect_target,
            flush
        )

        return

    package = Path(args.package).expanduser().resolve(strict=True)

    print("================================")
    print(" KIMDECK BOOTSTRAP")
    print("================================")

    if args.command == "verify-backup":
        verify_backup(package, digest)
        return

    if args.command == "restore":

        require(args.target,
                "Target mount point required")

        target = Path(args.target).resolve(strict=True)

        info = inspect_target(target)

        restore_backup(
            package, target, info,
            digest, inspect_target,
            flush, check_empty
        )

        return

    manifest = verify_package(package)

    if args.command == "verify-package":
        return

    require(args.target,
            "Target mount point required")

    target = Path(args.target).resolve(strict=True)

    require(
        target != package
        and target not in package.parents,
        "Package must not reside on target card"
    )

    info = inspect_target(target)

    if args.command in (
        "repair", "update", "verify", "verify-core",
        "verify-recovery"
    ):

        pending = sorted(
            entry.name
            for entry in target.iterdir()
            if entry.name.casefold().startswith(".kimdeck-")
        )

        if pending:
            for name in pending:
                print("UNFINISHED OPERATION:", name)

            raise RuntimeError(
                "Interrupted operation requires recovery"
            )

    if args.command == "repair":

        require(
            args.output,
            "Repair backup output directory required"
        )

        repair_installation(
            package,
            target,
            Path(args.output).expanduser(),
            info,
            digest,
            inspect_target,
            flush
        )

        return

    if args.command == "verify-recovery":

        verify_recovery(target, digest)

        return

    if args.command == "verify-core":

        verify_core(package, target, digest)

        return

    if args.command == "update":

        require(
            args.output,
            "Update backup output directory required"
        )

        require(
            args.from_package,
            "Current package required"
        )

        previous = Path(
            args.from_package
        ).expanduser().resolve(strict=True)

        verify_package(previous)

        update_installation(
            previous,
            package,
            target,
            Path(args.output).expanduser(),
            info,
            digest,
            inspect_target,
            flush
        )

        return

    if args.command == "verify":
        show_target(info)
        verify_tree(target, manifest)
        print("INSTALLED SYSTEM VERIFIED")
        return

    check_empty(target)
    check_space(package, target)

    if args.command == "plan":
        show_target(info)
        print("Target is empty.")
        print("INSTALLATION PLAN PASSED")
        print("No files were modified.")
        return

    install(
        package, target,
        manifest, info
    )


if __name__ == "__main__":

    try:
        main()

    except (
        RuntimeError,
        OSError,
        ValueError,
        EOFError,
        subprocess.CalledProcessError
    ) as error:

        raise SystemExit(
            "BOOTSTRAP STOPPED: " + str(error)
        )
