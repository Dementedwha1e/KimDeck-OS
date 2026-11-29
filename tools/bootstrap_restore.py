import os
import shutil
import tempfile

from bootstrap_backup import (
    snapshot, verify_backup
)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def restore_backup(
    backup, target, info,
    digest, inspect_target, flush,
    check_empty
):

    manifest = verify_backup(backup, digest)

    require(
        not any(
            name.split("/", 1)[0].casefold().startswith(".kimdeck-")
            for name in manifest["entries"]
        ),
        "Interrupted-state backup cannot be normally restored"
    )

    source = backup / "sd-root"

    require(
        backup.stat().st_dev != target.stat().st_dev,
        "Backup must be on a different filesystem"
    )

    require(
        (source / "KimDeck/system/kimdeck").is_file(),
        "Backup engine missing"
    )

    require(
        (source / "KimDeck/system/supervisor.sh").is_file(),
        "Backup supervisor missing"
    )

    require(
        (source / "A254/c0pyme").is_file(),
        "Backup startup hook missing"
    )

    check_empty(target)

    size = sum(
        item.get("size", 0)
        for item in manifest["entries"].values()
    )

    require(
        shutil.disk_usage(target).free
        >= size + 1048576,
        "Insufficient restore storage"
    )

    print("Backup:", backup)
    print("Device:", info["device"])
    print("Target:", target)
    print("Files will be restored to an empty drive.")
    print("No formatting will be performed.")

    expected = "RESTORE " + info["device"]

    print("Type exactly:", expected)

    require(
        input("> ") == expected,
        "Restoration cancelled"
    )

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    check_empty(target)

    require(
        snapshot(source, digest) == manifest["entries"],
        "Backup changed before restoration"
    )

    stage = target / tempfile.mkdtemp(
        prefix=".kimdeck-restore-",
        dir=target
    ).split("/")[-1]

    print("Staging:", stage)

    entries = sorted(
        source.iterdir(),
        key=lambda p: (
            p.name.casefold() == "a254",
            p.name.casefold()
        )
    )

    for item in entries:

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        destination = stage / item.name

        require(
            not item.is_symlink(),
            "Symbolic link refused"
        )

        if item.is_dir():
            shutil.copytree(
                item, destination,
                symlinks=True
            )
        else:
            shutil.copy2(
                item, destination,
                follow_symlinks=False
            )

    require(
        snapshot(stage, digest) == manifest["entries"],
        "Staged restoration mismatch"
    )

    print("STAGED RESTORATION VERIFIED")

    flush(target)

    for item in entries:

        require(
            inspect_target(target) == info,
            "Target device changed"
        )

        destination = target / item.name

        require(
            not os.path.lexists(destination),
            "Restore destination already exists"
        )

        os.rename(
            stage / item.name,
            destination
        )

        flush(target)

    final_expected = dict(manifest["entries"])

    final_expected[stage.name] = {
        "type": "directory"
    }

    require(
        snapshot(target, digest) == final_expected,
        "Installed restoration mismatch"
    )

    flush(target)

    require(
        inspect_target(target) == info,
        "Target device changed"
    )

    stage.rmdir()

    flush(target)

    print("RESTORATION SUCCESSFUL")
    print("All backup contents restored and verified.")
