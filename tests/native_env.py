"""Isolate Linux application settings in each test's existing temporary directory."""
import os
import sys

def isolate(root):
    if sys.platform == 'win32':
        return
    for key, folder in (('XDG_CONFIG_HOME','config'),('XDG_DATA_HOME','data'),
                        ('XDG_CACHE_HOME','cache'),('XDG_STATE_HOME','state')):
        os.environ[key] = str(root/'xdg'/folder)
