#!/usr/bin/env python3
"""Offline translation, UI-text, and identifier checks for the Sailfish app."""

import argparse
import json
import re
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

USER_FACING_CONTEXT = re.compile(r"\bqsTr\s*\(")
STRING_LITERAL = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
BANNED_TOKENS = (
    "gap_shifted",
    "ambiguous_earliest",
    "exact",
    "unique",
    "always_above",
    "always_below",
    "not_crossed",
    "tangent",
    "crosses_midnight",
    "no_daily_extremum",
    "morning_blue",
    "morning_golden",
    "evening_golden",
    "evening_blue",
    "pending",
    "good",
    "bad",
    "not_applicable",
    "warmup",
    "ready",
    "no_sensor",
    "stale",
    "invalid",
    "hold_flat",
    "tilt_unavailable",
    "declination_unavailable",
    "weak_field_caution",
    "invalid_input",
    "invalid_timezone",
    "skipped_date",
    "invalid_saved_data",
    "not_found",
    "internal",
    "unavailable",
    "permission_denied",
    "timeout",
    "cancelled",
    "persist_failed",
    "active_required",
    "generic",
    "empty_name",
    "duplicate_name",
    "invalid_coordinates",
    "invalid_date",
    "corrupt_saved_data",
    "loading",
    "current",
    "upcoming",
    "past",
    "solar_noon",
    "window_start",
    "window_end",
    "polar_day",
    "polar_night",
    "no_events",
    "schedule_error",
)
HEX_COLOR = re.compile(r"#[0-9a-fA-F]{3,8}\b")
ALLOWED_SYMBOLS = {"MN", "MN ", "N", "E", "S", "W", "°"}
ALLOWED_DATA = {
    "",
    " ",
    "0.1-1",
    "0.1-1\n",
    "harbour-solarcompass",
    "2d",
    "round",
    "butt",
    "center",
    "middle",
    "bold ",
    "px sans-serif",
    "https://github.com/wasserspiegelinfo/solar-compass",
    "https://github.com/wasserspiegelinfo/solar-compass/issues",
    "../components",
    "cover/CoverPage.qml",
    "LocationsPage.qml",
    "AboutPage.qml",
    "CompassPage.qml",
    "[startup-trace] %s\\n",
    "[startup-trace] %s %s\\n",
    "%1, %2",
    "%1 %2",
    "UTC%1%2:%3",
}
# Stable persisted sentinel used only for built-in GPS labels; UI text is
# localized at the QML presentation boundary.
CXX_STABLE_DATA_LITERALS = {"Current location"}
ALLOWED_LITERAL_PREFIXES = ("http://", "https://", "../", "image://")
DOMAIN_QML_PATTERNS = (
    (r"\bfunction\s+normalizeDegrees\b", "angle normalization helper in QML"),
    (r"\b(?:clockwiseSweep|noonOffset|starOffset)\b", "signed arc/sweep calculation in QML"),
    (r"%\s*360\b", "angle normalization in QML"),
    (r"\b(?:polarDay|polarNight)\s*=", "dial polar reason branching in QML"),
    (r"\bmagneticDeclinationDeg\b", "raw declination rounding in QML"),
    (r"while\s*\(\s*delta\s*>\s*180", "wedge delta clamping in QML"),
    (r"Math\.round\s*\(\s*Number\s*\(", "moved display rounding in QML"),
)


class Checker:
    def __init__(self, app_root: Path):
        self.root = app_root
        self.qml_dir = app_root / "qml"
        self.ts_dir = app_root / "translations"
        self.src_dir = app_root / "src"
        self.errors = []

    def error(self, message: str):
        self.errors.append(message)

    @staticmethod
    def decode_literal(literal: str) -> str:
        if literal.startswith("'"):
            literal = '"' + literal[1:-1].replace('"', '\\"') + '"'
        try:
            return json.loads(literal)
        except Exception:
            return literal[1:-1]

    @staticmethod
    def strip_comments(text: str) -> str:
        out = []
        i = 0
        n = len(text)
        while i < n:
            ch = text[i]
            if ch in "\"'":
                quote = ch
                out.append(ch)
                i += 1
                while i < n:
                    out.append(text[i])
                    if text[i] == "\\" and i + 1 < n:
                        i += 1
                        out.append(text[i])
                    elif text[i] == quote:
                        i += 1
                        break
                    i += 1
                continue
            if text.startswith("//", i):
                while i < n and text[i] != "\n":
                    i += 1
                continue
            if text.startswith("/*", i):
                end = text.find("*/", i + 2)
                if end == -1:
                    end = n
                out.extend("\n" if c == "\n" else " " for c in text[i:end + 2])
                i = end + 2
                continue
            out.append(ch)
            i += 1
        return "".join(out)

    @staticmethod
    def mask_range(chars, start, end):
        for i in range(start, end):
            if chars[i] != "\n":
                chars[i] = " "

    def extract_qstr(self, text: str):
        """Return (cleaned_text, [(source, line)])."""
        cleaned = self.strip_comments(text)
        chars = list(cleaned)
        calls = []
        for match in USER_FACING_CONTEXT.finditer(cleaned):
            start = match.start()
            i = match.end()
            depth = 1
            quote = None
            escaped = False
            while i < len(cleaned) and depth > 0:
                ch = cleaned[i]
                if quote:
                    if escaped:
                        escaped = False
                    elif ch == "\\":
                        escaped = True
                    elif ch == quote:
                        quote = None
                elif ch in "\"'":
                    quote = ch
                elif ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
                i += 1
            call_text = cleaned[start:i]
            arg = call_text[call_text.find("(") + 1:]
            literal = None
            for lit in STRING_LITERAL.finditer(arg):
                literal = lit.group(0)
                break
            if literal is not None:
                source = self.decode_literal(literal)
                line = cleaned.count("\n", 0, start) + 1
                calls.append((source, line))
            self.mask_range(chars, start, i)
        return "".join(chars), calls

    @staticmethod
    def is_allowed_literal(value: str) -> bool:
        if value in ALLOWED_DATA or value in ALLOWED_SYMBOLS:
            return True
        if value.startswith(ALLOWED_LITERAL_PREFIXES):
            return True
        if re.fullmatch(r"rgba?\([^)]*\)", value):
            return True
        if value and all(not ch.isalnum() for ch in value):
            return True
        return False

    def check_qml(self):
        extracted = {}
        for path in sorted(self.qml_dir.rglob("*.qml")):
            raw = path.read_text(encoding="utf-8")
            cleaned, calls = self.extract_qstr(raw)
            context = path.stem
            extracted.setdefault(context, set()).update(src for src, _ in calls)

            # Banned inline identifiers/resources and display formatting.
            stripped_raw = self.strip_comments(raw)
            for token in BANNED_TOKENS:
                pattern = re.compile(r"""["']""" + re.escape(token) + r"""["']""")
                for m in pattern.finditer(stripped_raw):
                    line = stripped_raw.count("\n", 0, m.start()) + 1
                    self.error(
                        f"{path}:{line}: inline identifier literal {token!r}; use appConstants"
                    )
            if "image://theme/" in stripped_raw:
                line = stripped_raw.count("\n", 0, stripped_raw.find("image://theme/")) + 1
                self.error(f"{path}:{line}: theme icon URL literal; use appConstants.icon")
            if re.search(r"\btoFixed\s*\(", stripped_raw):
                line = stripped_raw.count("\n", 0, stripped_raw.find("toFixed")) + 1
                self.error(f"{path}:{line}: display formatting with toFixed; use controller formatter")
            for m in HEX_COLOR.finditer(stripped_raw):
                line = stripped_raw.count("\n", 0, m.start()) + 1
                self.error(f"{path}:{line}: hard-coded color {m.group(0)}; use appConstants.colors")
            for pattern, message in DOMAIN_QML_PATTERNS:
                m = re.search(pattern, stripped_raw)
                if m:
                    line = stripped_raw.count("\n", 0, m.start()) + 1
                    self.error(f"{path}:{line}: {message}")

            # Any remaining non-qsTr string literal must be allowlisted data/symbol.
            for m in STRING_LITERAL.finditer(cleaned):
                value = self.decode_literal(m.group(0))
                if not self.is_allowed_literal(value):
                    line = cleaned.count("\n", 0, m.start()) + 1
                    self.error(
                        f"{path}:{line}: untranslatable user-facing literal {value!r}; wrap in qsTr"
                    )
        return extracted

    def load_catalog(self, path: Path):
        try:
            tree = ET.parse(path)
        except (ET.ParseError, OSError) as exc:
            self.error(f"{path}: invalid or unreadable TS catalog: {exc}")
            return None
        result = {}
        for ctx in tree.getroot().findall("context"):
            name = (ctx.findtext("name") or "").strip()
            messages = {}
            for msg in ctx.findall("message"):
                source = msg.findtext("source") or ""
                messages[source] = msg
            result[name] = messages
        return result

    def check_catalogs(self, extracted):
        base_path = self.ts_dir / "harbour-solarcompass.ts"
        de_path = self.ts_dir / "harbour-solarcompass-de.ts"
        base = self.load_catalog(base_path)
        de = self.load_catalog(de_path)
        if base is None or de is None:
            return
        if not base:
            self.error(f"{base_path}: catalog is empty or has no contexts")
        if not de:
            self.error(f"{de_path}: catalog is empty or has no contexts")
        if not base or not de:
            return

        base_sets = {c: set(m) for c, m in base.items()}
        de_sets = {c: set(m) for c, m in de.items()}
        for context, sources in extracted.items():
            missing = sources - base_sets.get(context, set())
            extra = base_sets.get(context, set()) - sources
            for source in sorted(missing):
                self.error(f"{base_path}: missing source in context {context}: {source!r}")
            for source in sorted(extra):
                self.error(f"{base_path}: stale source in context {context}: {source!r}")
        for context in sorted(set(base_sets) - set(extracted)):
            for source in sorted(base_sets[context]):
                self.error(f"{base_path}: stale context {context}: {source!r}")

        for context, messages in base.items():
            if de_sets.get(context) != set(messages):
                for source in sorted(set(messages) - de_sets.get(context, set())):
                    self.error(f"{de_path}: missing German message in {context}: {source!r}")
                for source in sorted(de_sets.get(context, set()) - set(messages)):
                    self.error(f"{de_path}: unexpected German message in {context}: {source!r}")
            for source, bmsg in messages.items():
                dmsg = de.get(context, {}).get(source)
                if dmsg is None:
                    continue
                plural_source = "%n" in source
                plural_message = bmsg.get("numerus") == "yes"
                if plural_source and not plural_message:
                    self.error(
                        f"{base_path}: plural source without numerus in {context}: {source!r}"
                    )
                btr = bmsg.find("translation")
                if plural_message:
                    if btr is None or len(btr.findall("numerusform")) == 0:
                        self.error(
                            f"{base_path}: numerus source lacks numerusform in {context}: {source!r}"
                        )
                dtr = dmsg.find("translation")
                if dtr is None:
                    self.error(f"{de_path}: missing translation in {context}: {source!r}")
                    continue
                if dtr.get("type"):
                    self.error(
                        f"{de_path}: {dtr.get('type')} translation in {context}: {source!r}"
                    )
                german_plural = dmsg.get("numerus") == "yes"
                if plural_message and not german_plural:
                    self.error(
                        f"{de_path}: German plural message lacks numerus in {context}: {source!r}"
                    )
                if german_plural and not plural_message:
                    self.error(
                        f"{de_path}: unexpected numerus metadata in {context}: {source!r}"
                    )
                if plural_message or german_plural:
                    forms = [f.text or "" for f in dtr.findall("numerusform")]
                    if len(forms) < 2 or any(not f.strip() for f in forms):
                        self.error(
                            f"{de_path}: incomplete German plural forms in {context}: {source!r}"
                        )
                elif not (dtr.text or "").strip():
                    self.error(f"{de_path}: empty German translation in {context}: {source!r}")

    def check_cpp(self):
        files = sorted(list(self.src_dir.glob("*.cpp")) + list(self.src_dir.glob("*.h")))
        for path in files:
            text = self.strip_comments(path.read_text(encoding="utf-8"))
            if "error_message" in text:
                line = text.count("\n", 0, text.find("error_message")) + 1
                self.error(f"{path}:{line}: raw FFI error_message must stay internal")
            if re.search(r"Q_PROPERTY\((?:QString|bool|int|double|qlonglong|QVariantList|QVariantMap)\s+(?:dayError|savedError|searchError|gpsError|startupError)\b", text):
                self.error(f"{path}: raw user-facing error property remains")
            for m in re.finditer(r'"((?:\\.|[^"\\])*)"', text):
                value = m.group(1)
                if value in ALLOWED_DATA or value.startswith(ALLOWED_LITERAL_PREFIXES):
                    continue
                if re.fullmatch(r"rgba?\([^)]*\)", value):
                    continue
                if path.name == "solarids.h" and value in CXX_STABLE_DATA_LITERALS:
                    continue
                if value and all(not ch.isalnum() for ch in value):
                    continue
                if " " in value:
                    line = text.count("\n", 0, m.start()) + 1
                    self.error(
                        f"{path}:{line}: hard-coded user-facing C++ text {value!r}; move to QML qsTr"
                    )

    def run(self):
        extracted = self.check_qml()
        self.check_catalogs(extracted)
        self.check_cpp()
        return self.errors


def write_fixture(root: Path, qml: str, base_sources, de_sources, cpp: str = ""):
    (root / "qml").mkdir(parents=True)
    (root / "translations").mkdir()
    (root / "src").mkdir()
    (root / "qml" / "Test.qml").write_text(qml, encoding="utf-8")
    (root / "src" / "controller.cpp").write_text(cpp, encoding="utf-8")

    def write_ts(path, translation_builder):
        lines = [
            '<?xml version="1.0" encoding="utf-8"?>',
            "<!DOCTYPE TS>",
            '<TS version="2.1" language="de_DE">',
            "<context>",
            "    <name>Test</name>",
        ]
        for source in base_sources:
            numerus = "%n" in source
            attr = ' numerus="yes"' if numerus else ""
            lines.append(f"    <message{attr}>")
            lines.append(f"        <source>{source}</source>")
            if numerus and translation_builder(source) == '        <translation type="unfinished"></translation>':
                lines.append('        <translation type="unfinished"><numerusform></numerusform></translation>')
            else:
                lines.append(translation_builder(source))
            lines.append("    </message>")
        lines.extend(["</context>", "</TS>", ""])
        path.write_text("\n".join(lines), encoding="utf-8")

    write_ts(
        root / "translations" / "harbour-solarcompass.ts",
        lambda source: '        <translation type="unfinished"></translation>',
    )
    write_ts(root / "translations" / "harbour-solarcompass-de.ts", de_sources)


def self_test():
    cases = []

    def run_case(name, expected_error, qml, base, de, cpp=""):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_fixture(root, qml, base, de, cpp)
            errors = Checker(root).run()
            if expected_error is None and errors:
                raise AssertionError(f"self-test {name}: expected pass, got {errors}")
            if expected_error is not None and not any(expected_error in e for e in errors):
                raise AssertionError(
                    f"self-test {name}: expected {expected_error!r}, got {errors}"
                )
            cases.append(name)

    run_case(
        "compliant",
        None,
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        ["Hello"],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "hard-coded QML",
        "untranslatable user-facing literal",
        'import QtQuick 2.0\nLabel { text: "Hello world" }\n',
        ["Hello"],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "unfinished German",
        "unfinished translation",
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        ["Hello"],
        lambda s: '        <translation type="unfinished">Hallo</translation>',
    )
    run_case(
        "missing plural form",
        "incomplete German plural forms",
        'import QtQuick 2.0\nLabel { text: qsTr("Results: %n", "", 2) }\n',
        ["Results: %n"],
        lambda s: '        <translation><numerusform>Ergebnis: %n</numerusform></translation>',
    )
    run_case(
        "catalog mismatch",
        "missing source",
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "inline identifier",
        "inline identifier literal",
        'import QtQuick 2.0\nItem { property bool x: kind === "gap_shifted" }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "raw C++ error",
        "raw FFI error_message",
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        ["Hello"],
        lambda s: "        <translation>Hallo</translation>",
        cpp='QString x = fromRust(error_message);\n',
    )
    run_case(
        "raw C++ prose",
        "hard-coded user-facing C++ text",
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        ["Hello"],
        lambda s: "        <translation>Hallo</translation>",
        cpp='QString x = "Could not save settings";\n',
    )
    run_case(
        "theme URL",
        "theme icon URL literal",
        'import QtQuick 2.0\nIcon { source: "image://theme/icon-m-edit" }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "display toFixed",
        "display formatting with toFixed",
        'import QtQuick 2.0\nLabel { text: value.toFixed(1) }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "hard-coded color",
        "hard-coded color",
        'import QtQuick 2.0\nItem { color: "#3fa9d6" }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "domain normalization",
        "angle normalization helper in QML",
        'import QtQuick 2.0\nItem { function normalizeDegrees(d) { return d % 360 } }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "domain sweep",
        "signed arc/sweep calculation in QML",
        'import QtQuick 2.0\nItem { property double x: clockwiseSweep + 1 }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "domain polar branch",
        "dial polar reason branching in QML",
        'import QtQuick 2.0\nItem { property bool x: false\nfunction f() { var polarDay = true } }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "domain declination rounding",
        "raw declination rounding in QML",
        'import QtQuick 2.0\nItem { property double x: appController.magneticDeclinationDeg }\n',
        [],
        lambda s: "        <translation>Hallo</translation>",
    )
    run_case(
        "allowed drawing and text helpers",
        None,
        'import QtQuick 2.0\nItem {\n'
        '    function paint(deg, outer, count) {\n'
        '        var a = (deg - 90) * Math.PI / 180\n'
        '        var x = Math.cos(a) * outer\n'
        '        var slider = Math.round(value)\n'
        '        var fontSize = Math.round(outer * 0.10)\n'
        '        return qsTr("%n minutes", "", count) + x + slider + fontSize\n'
        '    }\n'
        '}\n',
        ["%n minutes"],
        lambda s: '        <translation><numerusform>%n Minute</numerusform><numerusform>%n Minuten</numerusform></translation>',
    )
    run_case(
        "C++ current-location prose",
        "hard-coded user-facing C++ text",
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        ["Hello"],
        lambda s: "        <translation>Hallo</translation>",
        cpp='QString x = "Current location";\n',
    )
    run_case(
        "parameterized C++ prose",
        "hard-coded user-facing C++ text",
        'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
        ["Hello"],
        lambda s: "        <translation>Hallo</translation>",
        cpp='QString x = "Could not save location: %1";\n',
    )
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        write_fixture(
            root,
            'import QtQuick 2.0\nLabel { text: qsTr("Hello") }\n',
            ["Hello"],
            lambda s: "        <translation>Hallo</translation>",
        )
        (root / "translations" / "harbour-solarcompass.ts").write_text(
            '<TS version="2.1"/>', encoding="utf-8"
        )
        errors = Checker(root).run()
        if not any("catalog is empty or has no contexts" in e for e in errors):
            raise AssertionError(f"self-test empty catalog: got {errors}")
        cases.append("empty catalog")
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        write_fixture(
            root,
            'import QtQuick 2.0\nLabel { text: qsTr("Results: %n", "", 2) }\n',
            ["Results: %n"],
            lambda s: "        <translation><numerusform>Ergebnis: %n</numerusform><numerusform>Ergebnisse: %n</numerusform></translation>",
        )
        de_path = root / "translations" / "harbour-solarcompass-de.ts"
        de_path.write_text(de_path.read_text(encoding="utf-8").replace(' numerus="yes"', ""), encoding="utf-8")
        errors = Checker(root).run()
        if not any("German plural message lacks numerus" in e for e in errors):
            raise AssertionError(f"self-test German plural metadata: got {errors}")
        cases.append("German plural metadata")
    print("i18n self-test OK:", ", ".join(cases))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    app_root = Path(__file__).resolve().parents[1]
    errors = Checker(app_root).run()
    if errors:
        for err in errors:
            print(f"FAIL: {err}", file=sys.stderr)
        print(f"i18n check failed with {len(errors)} error(s)", file=sys.stderr)
        return 1
    print("i18n check OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
