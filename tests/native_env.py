"""Isolate application settings for parallel native integration tests."""
import os
import sys

def isolate(root):
    if sys.platform == 'win32':
        os.environ['LOCALAPPDATA'] = str(root/'local')
        os.environ['APPDATA'] = str(root/'roaming')
        return
    for key, folder in (('XDG_CONFIG_HOME','config'),('XDG_DATA_HOME','data'),
                        ('XDG_CACHE_HOME','cache'),('XDG_STATE_HOME','state')):
        os.environ[key] = str(root/'xdg'/folder)
