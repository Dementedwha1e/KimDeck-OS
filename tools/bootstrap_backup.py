import json
import os
import shutil
import tempfile

from datetime import datetime
from pathlib import Path


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def snapshot(root, digest):

    require(
        root.is_dir() and not root.is_symlink(),
        "Invalid backup tree"
    )

    entries = {}

    root_device = root.stat().st_dev

    for path in sorted(root.rglob("*")):

        name = path.relative_to(root).as_posix()

        require(
            not path.is_symlink(),
            "Symbolic link refused: " + name
        )

        require(
            path.stat().st_dev == root_device,
            "Nested filesystem refused: " + name
        )

        if path.is_dir():

            entries[name] = {
                "type": "directory"
            }

        elif path.is_file():

            entries[name] = {
                "type": "file",
                "size": path.stat().st_size,
                "sha256": digest(path)
            }

        else:

            raise RuntimeError(
                "Unsupported file: " + name
            )

    return entries


def verify_backup(backup, digest):

    require(
        not (backup / "BACKUP.json").is_symlink(),
        "Invalid backup manifest"
    )

    manifest = json.loads(
        (backup / "BACKUP.json").read_text()
    )

    require(
        manifest["format"] == 1,
        "Unsupported backup format"
    )

    actual = snapshot(
        backup / "sd-root",
        digest
    )

    require(
        actual == manifest["entries"],
        "Backup content or checksum mismatch"
    )

    files = sum(
        item["type"] == "file"
        for item in actual.values()
    )

    directories = sum(
        item["type"] == "directory"
        for item in actual.values()
    )

    print("Files verified:", files)
    print("Directories verified:", directories)
    print("BACKUP VERIFIED")

    return manifest


def create_backup(
    target, output, info,
    digest, inspect_target, flush
):

    output = output.resolve(strict=True)

    require(
        output.is_dir(),
        "Backup destination must exist"
    )

    require(
        output != target
        and target not in output.parents,
        "Backup destination cannot be on source drive"
    )

    require(
        output.stat().st_dev != target.stat().st_dev,
        "Backup must use a different filesystem"
    )

    require(
        (target / "KimDeck").is_dir()
        or any(
            p.name.casefold().startswith(".kimdeck-")
            and p.is_dir()
            and not p.is_symlink()
            for p in target.iterdir()
        ),
        "KimDeck installation not found"
    )

    require(
        inspect_target(target) == info,
        "Source device changed"
    )

    print("Inspecting source contents")

    original = snapshot(target, digest)

    size = sum(
        item.get("size", 0)
        for item in original.values()
    )

    require(
        shutil.disk_usage(output).free
        >= size + 1048576,
        "Insufficient backup storage"
    )

    stamp = datetime.now().strftime(
        "%Y%m%d-%H%M%S"
    )

    stage = Path(tempfile.mkdtemp(
        prefix=".kimdeck-backup-",
        dir=output
    ))

    print("Creating backup:", stage)

    require(
        inspect_target(target) == info,
        "Source device changed"
    )

    shutil.copytree(
        target,
        stage / "sd-root",
        symlinks=True
    )

    require(
        inspect_target(target) == info,
        "Source device changed"
    )

    require(
        snapshot(target, digest) == original,
        "Source changed during backup"
    )

    manifest = {
        "format": 1,
        "created": datetime.now().isoformat(),
        "source_device": info["device"],
        "entries": original
    }

    (stage / "BACKUP.json").write_text(
        json.dumps(
            manifest,
            indent=2,
            sort_keys=True
        ) + "\n"
    )

    verify_backup(stage, digest)

    flush(stage)

    final = output / (
        "KimDeck-backup-" + stamp
        + "-" + stage.name.rsplit("-", 1)[-1]
    )

    require(
        not final.exists(),
        "Backup destination already exists"
    )

    os.rename(stage, final)

    flush(output)

    verify_backup(final, digest)

    print()
    print("BACKUP SUCCESSFUL")
    print("Backup:", final)

    return final
