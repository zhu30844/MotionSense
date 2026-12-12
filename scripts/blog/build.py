#!/usr/bin/env python3
"""Build the static blog site from docs/blog. See docs/manual/blog-site.md."""

import argparse
import html
import posixpath
import re
import shutil
import subprocess
import sys
from pathlib import Path

from markdown_it import MarkdownIt
from pygments import highlight
from pygments.formatters import HtmlFormatter
from pygments.lexers import get_lexer_by_name
from pygments.util import ClassNotFound

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
SRC = "docs/blog"

TEXT = {
    "en": {
        "lang": "en",
        "site": "MotionSense blog",
        "other": "简体中文",
        "edited": "Last edited",
        "index": "All posts",
        "owner_home": "{}'s home page",
        "source": "Source on GitHub",
        "search": "Search",
    },
    "zh": {
        "lang": "zh-CN",
        "site": "MotionSense 博客",
        "other": "English",
        "edited": "最后编辑",
        "index": "全部文章",
        "owner_home": "{} 的主页",
        "source": "GitHub 上的源文件",
        "search": "搜索",
    },
}

SWITCH = re.compile(r"^(English \| \[简体中文\]\(.*\)|\[English\]\(.*\) \| 简体中文)$")
CRUMBS = re.compile(r"^\[docs\]\(.*\)( / \[\w+\]\(.*\))*$")
EDITED = re.compile(r"^(?:Last edited: |最后编辑：)(\d{4}-\d{2}-\d{2})$")
ROW = re.compile(r"^\|[^|]*\|\s*\[[^\]]*\]\(([^)]+)\)\s*\|\s*(.*?)\s*\|$", re.M)
FORMATTER = HtmlFormatter(nowrap=True)


def lang_of(name):
    return "zh" if name.endswith("_cn.md") else "en"


def slug_of(name):
    stem = name[:-3]
    stem = stem[:-3] if stem.endswith("_cn") else stem
    return "" if stem == "README" else stem


def anchor_of(text, seen):
    # GitHub's rule: lower case, drop punctuation, spaces to hyphens.
    slug = re.sub(r"[^\w\- ]", "", text.strip().lower()).replace(" ", "-")
    n = seen.get(slug, 0)
    seen[slug] = n + 1
    return slug if n == 0 else f"{slug}-{n}"


def split_head(text):
    """Return title, date and the body without the lines GitHub needs."""
    lines = text.split("\n")
    title, date, body = lines[0][2:].strip(), "", []
    for line in lines[1:]:
        m = EDITED.match(line)
        if m:
            date = m.group(1)
        elif not (SWITCH.match(line) or CRUMBS.match(line)):
            body.append(line)
    return title, date, "\n".join(body).strip() + "\n"


def summaries(index):
    """What the folder's README says each post is about, by file name."""
    return {name: re.sub(r"[`*]", "", text) for name, text in ROW.findall(index)}


def first_paragraph(body):
    return " ".join(body.split("\n\n")[0].split())


class Site:
    def __init__(self, args):
        self.base = "/" + args.base.strip("/") + "/" if args.base.strip("/") else "/"
        self.blob = f"https://github.com/{args.repo}/blob/{args.commit}/"
        self.tree = f"https://github.com/{args.repo}/tree/{args.commit}/"
        self.edit = f"https://github.com/{args.repo}/blob/main/"
        self.origin = args.site.rstrip("/")
        self.owner = args.repo.split("/")[0]
        self.out = Path(args.out)
        self.broken = []

    def url(self, lang, slug):
        return f"{self.base}{lang}/{slug + '/' if slug else ''}"

    def rewrite(self, href, name):
        if re.match(r"^([a-z][a-z0-9+.-]*:|#|//)", href):
            return href
        path, _, frag = href.partition("#")
        frag = "#" + frag if frag else ""
        target = posixpath.normpath(posixpath.join(SRC, path))
        if target.startswith(".."):
            self.broken.append(f"{name}: {href} leaves the repository")
            return href
        if posixpath.dirname(target) == SRC and target.endswith(".md"):
            leaf = posixpath.basename(target)
            return self.url(lang_of(leaf), slug_of(leaf)) + frag
        if not (ROOT / target).exists():
            self.broken.append(f"{name}: {href} is not in the repository")
        kind = self.tree if (ROOT / target).is_dir() else self.blob
        return kind + target + frag

    def render(self, body, name):
        md = MarkdownIt("commonmark", {"html": False, "highlight": code}).enable("table")
        tokens = md.parse(body)
        seen = {}
        for i, tok in enumerate(tokens):
            if tok.type == "heading_open":
                plain = "".join(
                    c.content for c in tokens[i + 1].children
                    if c.type in ("text", "code_inline")
                )
                tok.attrSet("id", anchor_of(plain, seen))
            for child in tok.children or []:
                if child.type == "link_open":
                    child.attrSet("href", self.rewrite(child.attrGet("href"), name))
        return md.renderer.render(tokens, md.options, {})


def code(text, lang, _attrs):
    try:
        lexer = get_lexer_by_name(lang or "text")
    except ClassNotFound:
        lexer = get_lexer_by_name("text")
    return highlight(text, lexer, FORMATTER)


def build(args):
    site = Site(args)
    template = (HERE / "template.html").read_text(encoding="utf-8")
    if site.out.exists():
        shutil.rmtree(site.out)
    site.out.mkdir(parents=True)

    css = (HERE / "style.css").read_text(encoding="utf-8")
    light = HtmlFormatter(style="default").get_style_defs("pre")
    dark = HtmlFormatter(style="github-dark").get_style_defs("pre")
    css += f"\n{light}\n@media (prefers-color-scheme: dark) {{\n{dark}\n}}\n"
    (site.out / "style.css").write_text(css, encoding="utf-8")

    names = sorted(p.name for p in (ROOT / SRC).glob("*.md"))
    about = {}
    for readme in ("README.md", "README_cn.md"):
        about.update(summaries((ROOT / SRC / readme).read_text(encoding="utf-8")))
    pages = []
    for name in names:
        lang, slug = lang_of(name), slug_of(name)
        text = TEXT[lang]
        title, date, body = split_head((ROOT / SRC / name).read_text(encoding="utf-8"))
        twin = name[:-6] + ".md" if lang == "zh" else name[:-3] + "_cn.md"
        if twin not in names:
            site.broken.append(f"{name}: no {twin} beside it")
        if not slug:
            here = site.origin + site.base
            body = "\n\n".join(p for p in body.split("\n\n") if here not in p)
        content = site.render(body, name)
        other = "en" if lang == "zh" else "zh"
        if slug and name not in about:
            site.broken.append(f"{name}: no line in the folder's README")
        pages.append((site.origin + site.url(lang, slug), date))
        page = template
        fields = {
            "lang": text["lang"],
            "title": html.escape(title),
            "head_title": html.escape(title if slug else text["site"]),
            "site": text["site"],
            "base": site.base,
            "home": site.url(lang, ""),
            "root": site.origin + "/",
            "owner": html.escape(site.owner),
            "other_url": site.url(other, slug),
            "description": html.escape(about.get(name, "") if slug else first_paragraph(body)),
            "canonical": site.origin + site.url(lang, slug),
            "en_url": site.origin + site.url("en", slug),
            "zh_url": site.origin + site.url("zh", slug),
            "other": text["other"],
            "up_url": site.url(lang, "") if slug else site.origin + "/",
            "up": text["index"] if slug else html.escape(text["owner_home"].format(site.owner)),
            "search": text["search"],
            "meta": f'{text["edited"]} {date}' if date else "",
            "source_url": site.edit + SRC + "/" + name,
            "source": text["source"],
            "body_attr": "data-pagefind-body" if slug else "data-pagefind-ignore",
            "content": content,
        }
        for key, value in fields.items():
            page = page.replace("{{" + key + "}}", value)
        dest = site.out / lang / slug / "index.html"
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(page, encoding="utf-8")

    root = (HERE / "redirect.html").read_text(encoding="utf-8")
    (site.out / "index.html").write_text(root.replace("{{base}}", site.base), encoding="utf-8")
    urls = "".join(
        f"<url><loc>{loc}</loc>" + (f"<lastmod>{date}</lastmod>" if date else "") + "</url>\n"
        for loc, date in pages
    )
    (site.out / "sitemap.xml").write_text(
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' + urls + "</urlset>\n",
        encoding="utf-8",
    )
    (site.out / ".nojekyll").write_text("", encoding="utf-8")

    for line in site.broken:
        print("blog:", line, file=sys.stderr)
    print(f"blog: {len(names)} pages in {site.out}")
    return 1 if site.broken else 0


def main():
    head = subprocess.run(
        ["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True
    ).stdout.strip()
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", default=str(ROOT / "build" / "blog"))
    ap.add_argument("--base", default="/MotionSense/", help="path the site is served under")
    ap.add_argument("--site", default="https://zhu30844.github.io", help="origin the site is served from")
    ap.add_argument("--repo", default="zhu30844/MotionSense")
    ap.add_argument("--commit", default=head or "main", help="commit that source links point at")
    sys.exit(build(ap.parse_args()))


if __name__ == "__main__":
    main()
