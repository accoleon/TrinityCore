"""The few helpers the rotation compiler needs, kept beside it so the tree carries no import from
outside itself: the tree root, the argument parser, the MySQL string literal and an atomic write."""

from __future__ import annotations

import argparse
import os
import tempfile
from pathlib import Path


def tree_root() -> Path:
    """The TrinityCore tree this file is in (`contrib/bots/rotation-dsl/` -> the tree root)."""
    return Path(__file__).resolve().parents[3]


def parser(description: str, **kwargs) -> argparse.ArgumentParser:
    """An ArgumentParser that keeps a multi-paragraph description verbatim."""
    kwargs.setdefault("formatter_class", argparse.RawDescriptionHelpFormatter)
    return argparse.ArgumentParser(description=description, **kwargs)


def _escape_mysql(text):
    """The server's default sql_mode escaping (backslash escapes)."""
    return (text.replace("\\", "\\\\")
                .replace("'", "\\'")
                .replace("\n", "\\n")
                .replace("\r", "\\r")
                .replace("\x00", "\\0"))


def sql_literal(value, mode="mysql") -> str:
    """`value` as a MySQL token: `NULL`, a bare integer, or a backslash-escaped string literal."""
    if mode != "mysql":
        raise ValueError(f"unsupported literal mode {mode!r}")
    if value is None:
        return "NULL"
    if isinstance(value, int):
        return str(value)
    return "'" + _escape_mysql(str(value)) + "'"


def atomic_write(path, text, *, encoding="utf-8", newline=None) -> str:
    """Write `text` to `path` through a temp file in the same directory + `os.replace`."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    handle, tmp = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=str(path.parent))
    try:
        with os.fdopen(handle, "w", encoding=encoding, newline=newline) as fh:
            fh.write(text)
        try:
            mode = path.stat().st_mode & 0o777
        except OSError:
            umask = os.umask(0)
            os.umask(umask)
            mode = 0o666 & ~umask
        os.chmod(tmp, mode)
        os.replace(tmp, path)
    except BaseException:
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise
    return str(path)
