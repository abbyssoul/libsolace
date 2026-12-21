#!/usr/bin/env python3
"""Add a libsolace release to a conan-center-index checkout.

Copies the recipe from this repository into recipes/libsolace/all, and adds the version to
conandata.yml (with the SHA-256 of the release archive) and to config.yml.

Usage:
    add_version.py --cci <conan-center-index checkout> --recipe <packaging/conan-center/all>
                   --version 0.5.0 --url https://github.com/abbyssoul/libsolace/archive/v0.5.0.zip
"""
import argparse
import hashlib
import shutil
import sys
import urllib.request
from pathlib import Path


def sha256_of(url: str) -> str:
    digest = hashlib.sha256()
    with urllib.request.urlopen(url) as response:
        for chunk in iter(lambda: response.read(1 << 16), b""):
            digest.update(chunk)
    return digest.hexdigest()


def insert_after(path: Path, header: str, entry: str, version: str) -> None:
    """Insert entry right after the header line, so the newest version is listed first."""
    text = path.read_text()
    if f'"{version}":' in text or f"\n  {version}:" in text:
        sys.exit(f"{path}: version {version} is already listed")
    if header not in text:
        sys.exit(f"{path}: '{header.strip()}' not found")
    path.write_text(text.replace(header, header + entry, 1))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--cci", type=Path, required=True, help="conan-center-index checkout")
    parser.add_argument("--recipe", type=Path, required=True, help="recipe folder to copy (packaging/conan-center/all)")
    parser.add_argument("--version", required=True, help="version to add, without the 'v' prefix")
    parser.add_argument("--url", required=True, help="URL of the release source archive")
    args = parser.parse_args()

    recipe_root = args.cci / "recipes" / "libsolace"
    recipe_dir = recipe_root / "all"

    shutil.copy2(args.recipe / "conanfile.py", recipe_dir / "conanfile.py")
    shutil.copytree(args.recipe / "test_package", recipe_dir / "test_package", dirs_exist_ok=True)

    sha256 = sha256_of(args.url)
    insert_after(recipe_dir / "conandata.yml", "sources:\n",
                 f'  "{args.version}":\n    url: "{args.url}"\n    sha256: "{sha256}"\n', args.version)
    insert_after(recipe_root / "config.yml", "versions:\n",
                 f'  "{args.version}":\n    folder: all\n', args.version)

    print(f"Added libsolace {args.version} ({sha256})")


if __name__ == "__main__":
    main()
