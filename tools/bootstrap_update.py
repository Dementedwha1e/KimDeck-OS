import os
import shutil
import tempfile

from pathlib import Path

from bootstrap_engine import validate_engine

from bootstrap_backup import (
    snapshot,
    create_backup,
    verify_backup
)

ENGINE = "KimDeck/system/kimdeck"
PREVIOUS = "KimDeck/system/kimdeck.previous"
MANUAL = "KimDeck/backups/kimdeck.manual"
SUPERVISOR = "KimDeck/system/supervisor.sh"
HOOK = "A254/c0pyme"

CORE = (ENGINE, SUPERVISOR, HOOK)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def metadata(path, digest):

    require(
        path.is_file() and not path.is_symlink(),
        "Invalid system file: " + str(path)
    )

    return {
        "type": "file",
        "size": path.stat().st_size,
        "sha256": digest(path)
    }


def verify_core(package, target, digest):

    installed = snapshot(target, digest)

    for name in CORE:

        expected = metadata(
            package / "sd-root" / name,
            digest
        )

        require(
            installed.get(name) == expected,
            "Core checksum mismatch: " + name
        )

        print("CORE PASS:", name)

    print("ACTIVE SYSTEM VERIFIED")
    print("Recovery binaries are not validated by verify-core.")

    return installed


def update_installation(
    old, new, target, output, info,
    digest, inspect_target, flush
):

    require(
        old.stat().st_dev != target.stat().st_dev
        and new.stat().st_dev != target.stat().st_dev,
        "Packages must be on a different filesystem"
    )

    require(
        not any(
            p.name.startswith(".kimdeck-")
            for p in target.iterdir()
        ),
        "Interrupted operation requires recovery"
    )

    print("=== VERIFY CURRENT INSTALLATION ===")

    original = verify_core(old, target, digest)

    for name in (PREVIOUS, MANUAL):

        entry = original.get(name, {})

        require(
            entry.get("type") == "file"
            and entry.get("size", 0) > 0,
            "Missing recovery binary: " + name
        )

        validate_engine(target / name)

    expected = dict(original)

    expected[PREVIOUS] = original[ENGINE]

    for name in CORE:

        expected[name] = metadata(
            new / "sd-root" / name,
            digest
        )

    require(
        expected[ENGINE] != original[ENGINE],
        "Update engine is identical"
    )

    sources = {
        PREVIOUS: target / ENGINE,
        SUPERVISOR: new / "sd-root" / SUPERVISOR,
        ENGINE: new / "sd-root" / ENGINE,
        HOOK: new / "sd-root" / HOOK
    }

    changes = [
        name for name in sources
        if original.get(name) != expected[name]
    ]

    required_space = sum(
        expected[name]["size"]
        for name in changes
    )

    require(
        shutil.disk_usage(target).free
        >= required_space + 1048576,
        "Insufficient update storage"
    )

    print()
    print("Current package:", old)
    print("Incoming package:", new)
    print("Target:", target)
    print("Old engine:", original[ENGINE]["sha256"])
    print("New engine:", expected[ENGINE]["sha256"])

    for name in changes:
        print("WILL REPLACE:", name)

    print("Manual backup will be preserved.")
    print("Personal data will be preserved.")
    print("Complete backup will be created first.")

    confirmation = "UPDATE " + info["device"]

    print("Type exactly:", confirmation)

    require(
        input("> ") == confirmation,
        "Update cancelled"
    )

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    require(
        snapshot(target, digest) == original,
        "Installation changed during inspection"
    )

    backup = create_backup(
        target, output, info,
        digest, inspect_target, flush
    )

    manifest = verify_backup(backup, digest)

    require(
        manifest["entries"] == original,
        "Pre-update backup mismatch"
    )

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    require(
        snapshot(target, digest) == original,
        "Installation changed during backup"
    )

    stage = Path(tempfile.mkdtemp(
        prefix=".kimdeck-update-",
        dir=target
    ))

    staged = {}

    for index, name in enumerate(changes):

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        temp = stage / str(index)

        shutil.copy2(sources[name], temp)

        require(
            metadata(temp, digest) == expected[name],
            "Staged update mismatch: " + name
        )

        staged[name] = temp

        print("STAGED:", name)

    flush(target)

    # Publish fallback first and startup hook last.

    for name in changes:

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        os.replace(
            staged[name],
            target / name
        )

        flush(target)

        require(
            metadata(target / name, digest)
            == expected[name],
            "Installed update mismatch: " + name
        )

        print("UPDATED:", name)

    final_expected = dict(expected)

    final_expected[stage.name] = {
        "type": "directory"
    }

    require(
        snapshot(target, digest) == final_expected,
        "Unexpected installation changes detected"
    )

    flush(target)

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    stage.rmdir()

    flush(target)

    verify_core(new, target, digest)

    print()
    print("UPDATE SUCCESSFUL")
    print("Previous engine preserved as fallback.")
    print("Manual backup and personal data preserved.")
    print("Pre-update backup:", backup)
