"""Check that each Japanese page and its English page have the same heading ids in the same order,
so that the language switch can keep the #fragment. Ids must be ASCII kebab-case; a heading with
no explicit { #id } gets a Japanese slug and fails that check."""
import html
import logging
import os
import re

log = logging.getLogger("mkdocs.hooks.anchor_ids")

ARTICLE = re.compile(r'<article\b.*?</article>', re.S)
HEADING_ID = re.compile(r'<h[2-4]\b[^>]*\bid="([^"]+)"')
VALID = re.compile(r'^[a-z0-9]+(-[a-z0-9]+)*$')


def heading_ids(path):
    with open(path, encoding="utf-8") as f:
        text = f.read()
    article = ARTICLE.search(text)
    return [html.unescape(i) for i in HEADING_ID.findall(article.group(0) if article else "")]


def check_page(name, ja, en):
    """Return the problems found in one page pair, given the ids of each language."""
    problems = []
    for lang, ids in (("ja", ja), ("en", en)):
        for i in ids:
            if not VALID.match(i):
                problems.append('%s (%s): heading id "%s" is not lowercase ASCII kebab-case' % (name, lang, i))
        dup = sorted({i for i in ids if ids.count(i) > 1})
        if dup:
            problems.append("%s (%s): heading ids repeat: %s" % (name, lang, ", ".join(dup)))
    if ja != en:
        problems.append("%s: heading ids differ between ja %s and en %s" % (name, ja, en))
    return problems


def on_post_build(config):
    # The i18n plugin builds Japanese first and English into en/, both with the same site_dir;
    # check after the English build, when both exist
    if config["theme"]["language"] != "en":
        return
    root = config["site_dir"]
    site = os.path.join(root, "en")
    for dirpath, _, files in os.walk(root):
        if "index.html" not in files:
            continue
        rel = os.path.relpath(dirpath, root)
        if rel == "en" or rel.startswith("en" + os.sep):
            continue
        en = os.path.join(site, rel, "index.html")
        if not os.path.isfile(en):
            continue
        name = rel.replace(os.sep, "/") if rel != "." else "(home)"
        for problem in check_page(name, heading_ids(os.path.join(dirpath, "index.html")), heading_ids(en)):
            log.warning(problem)
