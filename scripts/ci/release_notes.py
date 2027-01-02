#!/usr/bin/env python3
"""Generate GitHub release notes from the RPM spec changelog."""

import argparse
import pathlib
import re
import sys


def normalized_version(version: str) -> str:
    if not re.fullmatch(r"[0-9]+(?:\.[0-9]+)*", version):
        raise ValueError(f"invalid version: {version!r}")
    parts = version.split(".")
    while len(parts) < 3:
        parts.append("0")
    return ".".join(parts)


def spec_version(spec_text: str) -> str:
    version_match = re.search(r"^Version:\s*(\S+)", spec_text, re.MULTILINE)
    if not version_match:
        raise ValueError("spec file has no Version field")
    version = version_match.group(1)
    normalized_version(version)
    return version


def parse_changelog(spec_text: str):
    changelog_match = re.search(r"^%changelog\s*$", spec_text, re.MULTILINE)
    if not changelog_match:
        raise ValueError("spec file has no %changelog section")
    entries = []
    current = None
    for raw_line in spec_text[changelog_match.end() :].splitlines():
        line = raw_line.strip()
        if line.startswith("* "):
            match = re.search(r"(?:\s-\s*|\s)([0-9][^\s]*)$", line)
            if not match:
                raise ValueError(f"unrecognized changelog header: {raw_line}")
            version = match.group(1).rsplit("-", 1)[0]
            current = {"version": version, "bullets": []}
            entries.append(current)
        elif line.startswith("- ") and current is not None:
            current["bullets"].append(line[2:].strip())
        elif line and current is not None and current["bullets"]:
            current["bullets"][-1] += " " + line
    if not entries:
        raise ValueError("no changelog entries found")
    return entries


def build_notes(tag: str, spec_text: str, asset: str = "", sha256: str = "") -> str:
    version = spec_version(spec_text)
    tag_version = tag[1:] if tag.startswith("v") else tag
    if normalized_version(tag_version) != normalized_version(version):
        raise ValueError(
            f"tag {tag} does not match spec Version {version} "
            f"(expected tag v{normalized_version(version)})"
        )
    entries = parse_changelog(spec_text)
    lines = ["## Changelog", ""]
    for entry in entries:
        lines.append(f"### {normalized_version(entry['version'])}")
        for bullet in entry["bullets"]:
            lines.append(f"- {bullet}")
        lines.append("")
    if asset:
        lines.extend(["## Package", "", f"Sailfish OS RPM attached: `{asset}`"])
        if sha256:
            lines.append(f"SHA-256: `{sha256}`")
        lines.append("")
    return "\n".join(lines).rstrip()


def self_test():
    spec = """Name: test
Version: 0.1
%changelog
* Thu Dec 31 2026 Tester <test@example.com> - 0.1-1
- Initial release
  continued detail
"""
    assert normalized_version("0.1") == "0.1.0"
    try:
        normalized_version("")
    except ValueError:
        pass
    else:
        raise AssertionError("empty version was accepted")
    assert spec_version(spec) == "0.1"
    assert parse_changelog("# update %changelog\n" + spec)[0]["version"] == "0.1"
    assert parse_changelog(
        spec.replace(" - 0.1-1", " 0.1-1")
    )[0]["version"] == "0.1"
    entries = parse_changelog(spec)
    assert entries == [{"version": "0.1", "bullets": ["Initial release continued detail"]}]
    notes = build_notes("v0.1.0", spec, "harbour-test-0.1-1.aarch64.rpm", "abc123")
    assert "### 0.1.0" in notes
    assert "- Initial release continued detail" in notes
    assert "`harbour-test-0.1-1.aarch64.rpm`" in notes
    assert "SHA-256: `abc123`" in notes
    try:
        build_notes("v0.2.0", spec)
    except ValueError as error:
        assert "does not match spec Version" in str(error)
    else:
        raise AssertionError("tag/spec mismatch was accepted")
    print("release notes self-test OK")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--tag", default="", help="release tag, e.g. v0.1.0")
    parser.add_argument(
        "--spec", default="apps/sailfish/rpm/harbour-solarcompass.spec"
    )
    parser.add_argument("--asset", default="")
    parser.add_argument("--sha256", default="")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    if not args.tag:
        parser.error("--tag is required unless --self-test is used")
    try:
        spec_text = pathlib.Path(args.spec).read_text(encoding="utf-8")
        print(build_notes(args.tag, spec_text, args.asset, args.sha256))
    except (OSError, ValueError) as error:
        sys.exit(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
