#!/usr/bin/env python3
"""Archived one-time documentation patch from 4 December 2026.

The intended changes have been applied to the canonical specification sources,
the generated cahier mirror, decision records and the phase tracker on branch
`chore/docs-security-consistency-2026-12-04`.

This file is retained as a trace of the earlier maintenance task. It is
intentionally non-mutating: do not replay the original text substitutions,
which target pre-correction wording and are no longer applicable.

For future specification edits:
  1. Edit the appropriate files under spec/.
  2. Run: python Tools/split_spec.py join
  3. Run: python Tools/split_spec.py check
  4. Run: python Tools/validate_project.py
"""

from __future__ import annotations

import sys


def main() -> int:
    print(
        "This one-time patch has already been applied. "
        "No files were changed. Use the documented spec workflow for future edits."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
