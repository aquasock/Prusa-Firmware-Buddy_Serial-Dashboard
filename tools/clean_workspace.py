#!/usr/bin/env python3
"""
clean_workspace.py

Safely remove ignored build artifacts and local development files from
Prusa-Firmware-Buddy_Serial-Dashboard.

This script uses `git clean -X`, so it only removes files and directories
that Git already considers ignored. Tracked repository files are never
removed by this script.

Run from anywhere inside the repository.
"""

from __future__ import annotations

import argparse
import subprocess
from pathlib import Path

PROJECT_NAME = "Prusa-Firmware-Buddy_Serial-Dashboard"


def run_git(
    root: Path,
    args: list[str],
    *,
    capture_output: bool = False,
) -> subprocess.CompletedProcess[str]:
    """Run a Git command from the repository root."""
    return subprocess.run(
        ["git", *args],
        cwd=root,
        check=True,
        text=True,
        capture_output=capture_output,
    )


def repository_root() -> Path:
    """Return the root directory of the current Git repository."""
    try:
        result = subprocess.run(
            ["git", "rev-parse", "--show-toplevel"],
            check=True,
            text=True,
            capture_output=True,
        )
    except FileNotFoundError:
        raise SystemExit("Error: Git is not installed or not in PATH.")
    except subprocess.CalledProcessError:
        raise SystemExit(
            "Error: this script must be run from inside a Git repository.")

    return Path(result.stdout.strip()).resolve()


def tracked_changes_exist(root: Path) -> bool:
    """Return True if tracked files have staged or unstaged changes."""
    result = run_git(
        root,
        ["status", "--porcelain", "--untracked-files=no"],
        capture_output=True,
    )

    return bool(result.stdout.strip())


def ignored_cleanup_preview(root: Path) -> list[str]:
    """
    Return the files and directories Git would remove.

    -n  Dry run
    -d  Include directories
    -X  Remove ignored files only
    """
    result = run_git(
        root,
        ["clean", "-ndX"],
        capture_output=True,
    )

    return [line for line in result.stdout.splitlines() if line.strip()]


def perform_cleanup(root: Path) -> None:
    """
    Remove ignored files and directories.

    -f  Required by Git before deletion
    -d  Include directories
    -X  Remove ignored files only
    """
    run_git(
        root,
        ["clean", "-fdX"],
    )


def show_status(root: Path) -> None:
    """Display repository status after cleanup."""
    print("\nGit status:\n")

    run_git(
        root,
        ["status", "--short"],
    )


def confirm_cleanup() -> bool:
    """Ask the user to confirm the cleanup."""
    answer = input("\nRemove these ignored files? [y/N] ")
    return answer.strip().lower() in {"y", "yes"}


def parse_args() -> argparse.Namespace:
    """Parse command-line arguments."""
    parser = argparse.ArgumentParser(
        description=("Safely remove Git-ignored build artifacts and local "
                     "development files."))

    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="show what would be removed without deleting anything",
    )

    parser.add_argument(
        "--yes",
        action="store_true",
        help="skip the confirmation prompt",
    )

    return parser.parse_args()


def main() -> None:
    args = parse_args()
    root = repository_root()

    print()
    print(PROJECT_NAME)
    print("Workspace Cleanup")
    print(f"Repository: {root}")
    print()

    if tracked_changes_exist(root):
        print("Note: tracked files currently have staged or unstaged changes.")
        print("They are protected because this script only removes "
              "Git-ignored files.")
        print()

    preview = ignored_cleanup_preview(root)

    if not preview:
        print("No ignored build artifacts or local files need cleanup.")
        show_status(root)
        return

    print("Git reports the following ignored files/directories for removal:")
    print()

    for line in preview:
        print(f"  {line}")

    if args.dry_run:
        print("\nDry run only. Nothing was removed.")
        return

    if not args.yes and not confirm_cleanup():
        print("Cleanup aborted.")
        return

    print("\nCleaning ignored files...")
    perform_cleanup(root)

    print("\nWorkspace cleaned successfully.")

    show_status(root)


if __name__ == "__main__":
    main()
