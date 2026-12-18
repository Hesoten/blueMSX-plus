"""Put the blueMSX+ version into the header title: the name being published (MANUAL_VERSION,
set by the deploy workflow, e.g. preview), else the version in the source tree."""
import os
import re


def on_config(config):
    published = os.environ.get("MANUAL_VERSION")
    if published:
        config.extra["manual_version"] = published
        return config
    root = os.path.dirname(os.path.dirname(os.path.abspath(config.config_file_path)))
    path = os.path.join(root, "blueMSX", "Src", "BuildInfo", "version.h")
    with open(path, encoding="utf-8") as f:
        match = re.search(r'#define BLUE_MSX_VERSION "([^"]+)"', f.read())
    config.extra["manual_version"] = "v" + match.group(1)
    return config
