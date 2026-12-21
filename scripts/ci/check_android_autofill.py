#!/usr/bin/env python3
import re
import sys
import zipfile


def main(path):
    with zipfile.ZipFile(path) as apk:
        dex_files = [
            apk.read(name)
            for name in apk.namelist()
            if re.fullmatch(r"(?:base/dex/)?classes\d*\.dex", name)
        ]

    required = [
        b"Lio/github/deivadder/qtquickautofill/AutofillOverlay;",
        b"nativeAutofilled",
        b"addField",
        b"removeField",
        b"focusChanged",
        b"boundsChanged",
        b"visibilityChanged",
        b"valueChanged",
        b"requestFill",
        b"commit",
        b"cancel",
        b"install",
    ]
    missing = [name.decode() for name in required if not any(name + b"\0" in dex for dex in dex_files)]
    if missing:
        raise SystemExit(f"Autofill JNI symbols missing from {path}: {', '.join(missing)}")


if __name__ == "__main__":
    for path in sys.argv[1:]:
        main(path)
