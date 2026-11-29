import os
import shutil
import tempfile

from bootstrap_backup import (
    snapshot,
    create_backup,
    verify_backup
)

CORE_FILES = (
    "KimDeck/system/kimdeck",
    "KimDeck/system/supervisor.sh",
    "A254/c0pyme",
)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def repair_installation(
    package, target, output, info,
    digest, inspect_target, flush
):

    source = package / "sd-root"

    require(
        package.stat().st_dev != target.stat().st_dev,
        "Repair package must be on a different filesystem"
    )

    original = snapshot(target, digest)

    expected = dict(original)
    repairs = []

    print("=== REPAIR INSPECTION ===")

    for name in CORE_FILES:

        src = source / name
        dst = target / name

        require(
            dst.parent.is_dir()
            and not dst.parent.is_symlink(),
            "Required system directory missing: " + name
        )

        metadata = {
            "type": "file",
            "size": src.stat().st_size,
            "sha256": digest(src)
        }

        current = original.get(name)

        require(
            current is None
            or current["type"] == "file",
            "Unexpected system file type: " + name
        )

        expected[name] = metadata

        if current == metadata:

            print("HEALTHY:", name)

        else:

            reason = (
                "MISSING" if current is None
                else "DAMAGED OR DIFFERENT VERSION"
            )

            print(reason + ":", name)
            repairs.append(name)

    if not repairs:

        print("NO REPAIR REQUIRED")
        return

    print()
    required_space = sum(
        expected[name]["size"]
        for name in repairs
    )

    require(
        shutil.disk_usage(target).free
        >= required_space + 1048576,
        "Insufficient repair storage"
    )

    print("Repair package:", package)
    print("Target:", target)
    print("Files requiring repair:", len(repairs))
    print("Personal and recovery files will be preserved.")
    print("A verified backup will be created first.")
    print("Repair may replace a different installed version.")

    confirmation = "REPAIR " + info["device"]

    print("Type exactly:", confirmation)

    require(
        input("> ") == confirmation,
        "Repair cancelled"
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
        "Pre-repair backup mismatch"
    )

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    require(
        snapshot(target, digest) == original,
        "Installation changed during backup"
    )

    stage = target / (
        tempfile.mkdtemp(
            prefix=".kimdeck-repair-",
            dir=target
        ).split("/")[-1]
    )

    staged = {}

    for index, name in enumerate(repairs):

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        temp = stage / str(index)

        shutil.copy2(source / name, temp)

        require(
            temp.stat().st_size == expected[name]["size"]
            and digest(temp) == expected[name]["sha256"],
            "Staged repair verification failed: " + name
        )

        staged[name] = temp

        print("STAGED:", name)

    flush(target)

    # The startup hook is published last.

    for name in repairs:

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
            digest(target / name)
            == expected[name]["sha256"],
            "Installed repair mismatch: " + name
        )

        print("REPAIRED:", name)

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

    print()
    print("REPAIR SUCCESSFUL")
    print("Repaired files:", len(repairs))
    print("All other files and directories preserved.")
    print("Pre-repair backup:", backup)
