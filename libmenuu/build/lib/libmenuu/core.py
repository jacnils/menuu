# libmenuu
# Glue between the settings classes and menuu itself

import json

from libmenuu import settings


def _native():
    try:
        import menuu
    except ImportError:
        raise RuntimeError(
            "the 'menuu' module is built into menuu, this file has to be run by menuu (as menuu.py) "
            "rather than by a Python interpreter on its own"
        ) from None

    return menuu


def load_settings(s):
    """Apply a settings.Settings object."""
    _native().apply(settings.serialize_to_json(s))
