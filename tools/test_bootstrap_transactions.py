import os
import shutil
import sys
import tempfile

from pathlib import Path
from unittest.mock import patch

import bootstrap as boot
import bootstrap_restore as restore
import bootstrap_repair as repair
import bootstrap_update as update

from bootstrap_backup import snapshot, verify_backup


OLD, NEW, BASELINE = map(
    Path, sys.argv[1:]
)

ENGINE = update.ENGINE
PREVIOUS = update.PREVIOUS

old_manifest = boot.verify_package(OLD)
boot.verify_package(NEW)

baseline = verify_backup(BASELINE, boot.digest)
passed = 0


def require(condition, message):

    if not condition:
        raise RuntimeError(message)


def fake_inspect(target):

    return {
        "device": "/dev/SIMULATED",
        "parent": "/dev/SIMULATED-DISK",
        "mount": str(target),
        "size": 31405899776,
        "uuid": "TEST-0001",
        "partuuid": "simulated-01",
        "identity": (
            target.stat().st_dev,
            0
        )
    }


def markers(target):

    return list(target.glob(".kimdeck-*"))


def run_case(operation, failure=None):

    global passed

    label = operation.upper() + " / " + (
        failure or "normal completion"
    )

    print()
    print("=" * 55)
    print("TEST:", label)

    with tempfile.TemporaryDirectory(
        prefix="kimdeck-target-",
        dir="/dev/shm"
    ) as target_dir:

        with tempfile.TemporaryDirectory(
            prefix="kimdeck-backups-"
        ) as output_dir:

            target = Path(target_dir)
            output = Path(output_dir)

            require(
                target.stat().st_dev
                != output.stat().st_dev,
                "Test filesystems must differ"
            )

            info = fake_inspect(target)

            if operation in ("repair", "update"):

                shutil.copytree(
                    BASELINE / "sd-root",
                    target,
                    dirs_exist_ok=True
                )

            if operation == "repair":

                with (target / ENGINE).open("ab") as f:
                    f.write(b"SIMULATED DAMAGE")

            original = snapshot(target, boot.digest)

            expected = dict(original)

            if operation == "install":

                expected = snapshot(
                    OLD / "sd-root",
                    boot.digest
                )

            elif operation == "restore":

                expected = dict(baseline["entries"])

            elif operation == "repair":

                for name in update.CORE:

                    expected[name] = update.metadata(
                        NEW / "sd-root" / name,
                        boot.digest
                    )

            elif operation == "update":

                expected[PREVIOUS] = original[ENGINE]

                for name in update.CORE:

                    expected[name] = update.metadata(
                        OLD / "sd-root" / name,
                        boot.digest
                    )

            def execute():

                with patch(
                    "builtins.input",
                    return_value=(
                        operation.upper()
                        + " /dev/SIMULATED"
                    )
                ):

                    if operation == "install":

                        boot.install(
                            OLD, target,
                            old_manifest, info
                        )

                    elif operation == "restore":

                        restore.restore_backup(
                            BASELINE, target, info,
                            boot.digest, fake_inspect,
                            boot.flush, boot.check_empty
                        )

                    elif operation == "repair":

                        repair.repair_installation(
                            NEW, target, output, info,
                            boot.digest, fake_inspect,
                            boot.flush
                        )

                    elif operation == "update":

                        update.update_installation(
                            NEW, OLD, target, output,
                            info, boot.digest,
                            fake_inspect, boot.flush
                        )

            injected = [False]

            def inject_extra_file():

                (target / "unexpected-test-file").write_bytes(
                    b"FINAL VERIFICATION FAILURE"
                )

                injected[0] = True

            real_verify_tree = boot.verify_tree
            real_rename = os.rename

            def failing_verify_tree(
                root, manifest,
                strict=False, stage=None
            ):

                if root == target and stage is not None:
                    inject_extra_file()

                return real_verify_tree(
                    root, manifest,
                    strict=strict, stage=stage
                )

            def failing_snapshot(root, digest):

                pending = markers(target)

                if (
                    root == target
                    and len(pending) == 1
                    and not any(pending[0].iterdir())
                    and not injected[0]
                ):

                    inject_extra_file()

                return snapshot(root, digest)

            def interrupted_rename(src, dst, *args, **kwargs):

                if Path(dst) == target / "A254":

                    injected[0] = True

                    raise RuntimeError(
                        "SIMULATED PUBLICATION INTERRUPTION"
                    )

                return real_rename(
                    src, dst, *args, **kwargs
                )

            with patch.object(
                boot, "inspect_target", fake_inspect
            ):

                try:

                    if failure == "final verification":

                        if operation == "install":

                            with patch.object(
                                boot,
                                "verify_tree",
                                failing_verify_tree
                            ):

                                execute()

                        else:

                            module = {
                                "restore": restore,
                                "repair": repair,
                                "update": update
                            }[operation]

                            with patch.object(
                                module,
                                "snapshot",
                                failing_snapshot
                            ):

                                execute()

                    elif failure == "publication interruption":

                        with patch(
                            "os.rename",
                            interrupted_rename
                        ):

                            execute()

                    else:

                        execute()

                except RuntimeError as exc:

                    require(
                        failure is not None
                        and injected[0],
                        "Unexpected failure: " + str(exc)
                    )

                    print("EXPECTED FAILURE:", exc)

                else:

                    require(
                        failure is None,
                        "Expected failure did not occur"
                    )

            if failure:

                pending = markers(target)

                require(
                    len(pending) == 1
                    and pending[0].is_dir(),
                    "Unfinished-operation marker lost"
                )

                if failure == "final verification":

                    require(
                        not any(pending[0].iterdir()),
                        "Expected empty final staging directory"
                    )

                    require(
                        (target / "unexpected-test-file").is_file(),
                        "Verification failure fixture missing"
                    )

                else:

                    require(
                        not (target / "A254").exists(),
                        "Startup hook published prematurely"
                    )

                print("PASS: Unfinished-operation marker retained")

            else:

                require(
                    not markers(target),
                    "Completed operation left a marker"
                )

                require(
                    snapshot(target, boot.digest) == expected,
                    "Final installation mismatch"
                )

                print("PASS: Complete tree verified")

            if operation in ("repair", "update"):

                backups = list(
                    output.glob("KimDeck-backup-*")
                )

                require(
                    len(backups) == 1,
                    "Expected one recovery backup"
                )

                manifest = verify_backup(
                    backups[0], boot.digest
                )

                require(
                    manifest["entries"] == original,
                    "Pre-operation backup mismatch"
                )

                print("PASS: Recovery backup preserved")

            passed += 1

            print("TEST PASSED:", label)


for operation in (
    "install", "restore", "repair", "update"
):

    run_case(operation, "final verification")


for operation in ("install", "restore"):

    run_case(operation, "publication interruption")


for operation in (
    "install", "restore", "repair", "update"
):

    run_case(operation)


require(passed == 10, "Incomplete test suite")

print()
print("ALL 10 TRANSACTION SAFETY TESTS PASSED")
