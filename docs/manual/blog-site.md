# The blog site

English | [简体中文](blog-site_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-13

The posts in [`docs/blog/`](../blog/README.md) are also published as a
searchable site on GitHub Pages, at
<https://zhu30844.github.io/MotionSense/>. Nothing else under `docs/` is
published. The Markdown files stay the source: there is nothing to add to a
post for the site, and the generated pages are not committed.

## What happens on a push

`.github/workflows/pages.yml` runs when a push to `main` touches
`docs/blog/`, `scripts/blog/` or the workflow itself. On a pull request it
builds and stops before deploying, so a broken link fails the pull request.

1. `scripts/blog/build.py` turns every post into a page, under `en/` or
   `zh/` by its `_cn` suffix. The folder's README becomes the list of posts.
2. `pagefind` reads the pages and writes the search index beside them, one
   per language. The search runs in the browser; there is no server.
3. The folder is uploaded and deployed to Pages.

The repository's Pages setting, under Settings, Pages, has to have its source
set to GitHub Actions. That is done once, by hand.

## What the build changes in a post

- The language line and the line of links back to the indexes are dropped;
  the page's header has them. The date moves under the title.
- A link to another post becomes a link to its page.
- The foot of a post links to the list of posts. The foot of the list links
  to the owner's home page instead, not to itself.
- In the list of posts, a paragraph that gives the site's own address is
  dropped: it is there for a reader on GitHub.
- Any other relative link, to a file or folder of this repository, becomes a
  link to it on GitHub at the commit the site was built from, so a post and
  the code it quotes stay matched.
- The build fails when a relative link points at nothing, when a post has
  no copy in the other language, or when it has no row in the folder's
  README.

## What search engines are given

- Each page's description is the post's line in the README's index, so a
  new post needs that row before it builds.
- Each page names its own address as the canonical one, and names its copy
  in the other language, so that the two are treated as one post in two
  languages and not as duplicates.
- `sitemap.xml` lists every page with its date. It is announced by the
  robots file at the root of `zhu30844.github.io`. That file is not here:
  the root is published from the owner's repository
  [zhu30844.github.io](https://github.com/zhu30844/zhu30844.github.io),
  and it has to change with the sitemap's address.

## Build it on your computer

```bash
pip install markdown-it-py Pygments
python3 scripts/blog/build.py --out /tmp/blog/MotionSense
npx -y pagefind --site /tmp/blog/MotionSense
python3 -m http.server -d /tmp/blog 8000
# open http://localhost:8000/MotionSense/
```

The site is served under `/MotionSense/`, so the folder has to carry that
name locally too. `--base` changes the prefix, `--site` the origin written
into the canonical addresses and the sitemap, `--repo` and `--commit` where
the links to source go.

## The pieces

| Piece | What it is |
|---|---|
| `.github/workflows/pages.yml` | The two jobs, and the versions of the tools |
| `scripts/blog/build.py` | Markdown to pages, and the rewriting of links |
| `scripts/blog/template.html` | The frame of every page, with the search box and the link to the owner's home page at the root |
| `scripts/blog/redirect.html` | The front page: sends a reader to Chinese when it is anywhere in the browser's list of languages, to English otherwise |
| `scripts/blog/style.css` | The look, light and dark |

## Not checked

Searching in Chinese was tried in desktop and phone-sized Chromium, not on a
phone. The search cuts a Chinese query into words in the browser, and Chrome
on Android has been reported to cut it differently and find less.

Whether any search engine has taken the pages in was not checked. The site
is not registered with a search engine's webmaster tools, so a crawler
reaches the posts through the links from the README and through the
sitemap that the robots file names.
