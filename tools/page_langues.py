# SPDX-License-Identifier: AGPL-3.0-or-later
"""Script PlatformIO (pre) du relais : écrit la page du boîtier dans les quatre langues (src/web/gen/) à partir de
relay/src/web/index.html et de traductions/. Un texte sans traduction reste en français (voir langues.py verifier)."""
import os
import sys

Import("env")  # noqa: F821 (fourni par PlatformIO)

sys.path.insert(0, os.path.join(env.subst("$PROJECT_DIR"), "..", "tools"))  # noqa: F821
import langues  # noqa: E402

langues.faire_page()