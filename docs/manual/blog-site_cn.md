# 博客站点

[English](blog-site.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-13

[`docs/blog/`](../blog/README_cn.md) 里的文章同时发布成 GitHub Pages 上一个可检索的站点：<https://zhu30844.github.io/MotionSense/>。`docs/` 下的其他内容不发布。Markdown 文件仍然是源头：文章不需要为站点加任何东西，生成的页面也不进仓库。

## 推送之后发生什么

推送到 `main` 且改动涉及 `docs/blog/`、`scripts/blog/` 或 workflow 本身时，`.github/workflows/pages.yml` 会运行。在 pull request 上它只构建、不部署，所以坏掉的链接会让 pull request 失败。

1. `scripts/blog/build.py` 把每篇文章变成一个页面，按 `_cn` 后缀放到 `en/` 或 `zh/` 下。这个目录的 README 成为文章列表。
2. `pagefind` 读这些页面，把搜索索引写在旁边，每种语言一份。搜索在浏览器里运行，没有服务端。
3. 这个目录被上传并部署到 Pages。

仓库的 Pages 设置（Settings，Pages）里，来源要设为 GitHub Actions。这一步手工做一次。

## 构建对文章做了什么

- 语言切换行和通向各级索引的那一行被去掉，页面的页眉里有它们。日期移到标题下面。
- 指向另一篇文章的链接，变成指向它的页面。
- 文章页脚链接到文章列表。列表自己的页脚改为链接到所有者的主页，不指向自己。
- 在文章列表里，给出站点自己地址的那一段被去掉：它是写给在 GitHub 上看的读者的。
- 其他相对链接，即指向本仓库里的文件或目录的，变成指向 GitHub 上构建站点所用的那个提交，这样文章和它引用的代码保持对应。
- 相对链接指向不存在的东西，某篇文章没有另一种语言的版本，或者它在这个目录的 README 里没有一行时，构建失败。

## 给搜索引擎的东西

- 每个页面的描述取自这篇文章在 README 索引里的那一行，所以新文章要先有这一行才能构建。
- 每个页面声明自己的地址是正本，并指出另一种语言的那一份，这样两者被当作同一篇文章的两种语言，而不是重复内容。
- `sitemap.xml` 列出每个页面和它的日期。它由 `zhu30844.github.io` 根上的 robots 文件声明。那个文件不在这里：根是从所有者的仓库 [zhu30844.github.io](https://github.com/zhu30844/zhu30844.github.io) 发布的，sitemap 的地址变了，它也要跟着改。

## 在自己的电脑上构建

```bash
pip install markdown-it-py Pygments
python3 scripts/blog/build.py --out /tmp/blog/MotionSense
npx -y pagefind --site /tmp/blog/MotionSense
python3 -m http.server -d /tmp/blog 8000
# open http://localhost:8000/MotionSense/
```

站点位于 `/MotionSense/` 之下，所以本地的目录也要叫这个名字。`--base` 改前缀，`--site` 改写进正本地址和 sitemap 的源站，`--repo` 和 `--commit` 改源码链接指向哪里。

## 每一块

| 哪一块 | 是什么 |
|---|---|
| `.github/workflows/pages.yml` | 两个 job，以及各工具的版本 |
| `scripts/blog/build.py` | Markdown 变成页面，以及链接的改写 |
| `scripts/blog/template.html` | 每个页面的骨架，带搜索框和通向根上所有者主页的链接 |
| `scripts/blog/redirect.html` | 首页：浏览器的语言列表里只要有中文，就把读者送到中文，否则送到英文 |
| `scripts/blog/style.css` | 外观，浅色和深色 |

## 没有验证的

中文搜索在桌面和手机尺寸的 Chromium 里试过，没有在手机上试过。搜索在浏览器里把中文查询切成词，有报告说 Android 上的 Chrome 切法不同，找到的更少。

没有检查过是否有搜索引擎收录了这些页面。站点没有登记到搜索引擎的站长工具，所以爬虫是顺着 README 里的链接，以及 robots 文件指出的 sitemap 找到文章的。
