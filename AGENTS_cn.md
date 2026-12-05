# 给编码代理的说明

[English](AGENTS.md) | 简体中文

最后编辑：2026-12-05

AI 代理在这个仓库里干活要守的规矩，以及东西去哪里查。这里只有规矩和指路：关于 MotionSense 已经知道的东西都在 [`docs/`](docs/README_cn.md) 里。`CLAUDE.md` 引入的是英文那份，所以各家工具读到的是同一份文字。

## 你在哪里

- MotionSense 是一个 Luckfox SDK fork 里的应用，以 submodule 的形式放在 `project/app/motionsense`。镜像从 SDK 的根目录构建。SDK 有自己的 `AGENTS.md`，讲它的 pull request、devcontainer 和 adb。
- 两个程序：`src/` 里的 C 守护进程和 `agent/` 里的 Go agent，前端在 `agent/web`。它们怎么配合见 [README](README_cn.md)。
- 原样装到板子上的东西（脚本和它们的配置）在 `onboard/` 里。在电脑上跑的脚本在 `scripts/` 里，只有日常命令 `ms` 例外，它留在根目录。向 buildroot 要什么，声明在 `buildroot/` 里。
- 哪个文件夹放什么，见 [`docs/README_cn.md`](docs/README_cn.md)。排查奇怪的问题之前先读 [`docs/devnotes/`](docs/devnotes/README_cn.md)；构建、烧录或升级板子之前先读 [`docs/manual/`](docs/manual/README_cn.md)。

## 学到的东西写进仓库

查明了什么、怎么测的、定了什么，都写进文档，和改动一起提交，或者紧跟着提交。不要留在你自己的记忆或笔记里：仓库的主人和别人一起干活，他们的代理只看得到仓库。

- 花了时间才弄清的 bug：`docs/devnotes/` 里的一行。
- 它是怎么查出来的，或者某件事怎么测：`docs/blog/` 里的一篇。
- 我们自己的某个部分怎么工作：`docs/design/`。要敲什么命令：`docs/manual/`。
- 一个决定或一个计划：`docs/roadmap/`。
- 哪里都不合适，就问该放哪里。

你自己的记忆里只留属于和你一起干活的那个人的东西：他要用什么语言回答，哪些机器是他的。

两个仓库都是公开的。主机名、网络名、别人网络里的地址、序列号、个人设备的型号、人名和地名都不要写。镜像本身定死的东西不算隐私，比如板子在 USB 网络上的地址。

## 文档

- 每份文档都是一对：一份英文，旁边一份文件名以 `_cn` 结尾的简体中文，就像 `README.md` 配 `README_cn.md`。两份在同一次改动里一起改，两个日期行都改成当天。
- 中英文两份在标题下面互相链接，写法照根目录那份 README。缺了的话，检查脚本会把该写的那一行打印出来。
- 英文按周围文件的样子硬换行。中文段落不换行。
- 链接相对于它所在的文件。文件改名、移动或删除时，搜它的路径，也搜它的文件名，并且把它的另一半一起挪。
- `docs/devnotes/` 里的文件只有表格行，没有别的。
- 每个文件夹的 README 在“索引”标题下列出这个文件夹里的每一份文档，各带一行说明它讲什么。新增文档时，在同一次改动里把它的那一行加上，中英文都加。
- `docs/` 下的每份文档，标题下面都有一行用来返回上层的索引：比如 `docs/design/` 里的文档，这一行是名为 `docs` 和 `design` 的两个链接，分别指向这两个文件夹的 README。缺了这一行时，检查脚本会把该写的那一行原样打印出来。
- 文档不署名。谁写了什么，看提交历史。
- 提交之前运行 `python3 -I -B .claude/skills/path-references/scripts/check.py`，把它报的问题改掉。每项检查的含义见它旁边的技能说明。

### `docs/blog/` 里的文章

- 一篇文章是把一件事交给手里有 SDK 的人：方法，SDK 要求什么、在它源码的哪里，有哪些坑，怎么检查，以及哪些没有验证。
- 开头之后写明是在什么上做的：哪块板子、什么存储、SDK 的哪个版本，以及没有在什么上试过。
- 指向上游源码时用路径加函数名或宏名，不用行号。每个链接都要确认能打开。
- 不要提别的项目的名字，也不要介绍本项目自己的工具：给出接口，或者读者能直接用的几行 shell。
- 在日期下面写明这是 AI 模型写的，有没有人审阅过，不写模型的版本。已有的文章就是样子。这是唯一保留的署名。

## 代码

- 注释：最多一行短的，说代码本身看不出来的事。不写长篇理由，不写历史。改到带长注释的行时，把注释缩短。
- Go agent 从不删除文件，也不截断不是它自己写的文件。要删的东西由板子上的脚本或守护进程去删：见 [updates_cn.md](docs/design/updates_cn.md)。
- Go agent 构建时不带 cgo。
- PC 模拟器（`vendor/pcsim` 和 `scripts/pcsim.sh`）是为了不用板子也能做前端：跑的是真的守护进程和真的 agent，产出的数据是板子上的格式。它模拟的是流程，不是板子。只是让它更像板子的改动，不要加。

## 改动

- 在分支上干活，开 pull request。`main` 只接受 squash 合并。一个 pull request 只讲一件事。
- 和你一起干活的人没说合并，就不要合并。
- 在说明里写改了什么、检查了什么、结果如何。没跑的东西要说没跑。
- 一个 pull request 以另一个的分支为基础时，要多做两步。前一个合并并删掉分支之前，先把后一个改成指向 `main`：基础分支一删，它就被关掉。squash 之后，后一个会和 `main` 冲突，尽管它已经包含了那些改动：先确认 `main` 的树和后一个当初所基于的那个提交相同，再 `git merge -s ours origin/main`。
- 这里合并之后，SDK 指向本仓库的指针由那边的一个 pull request 来挪。

## Issue

- issue 用来记还没做完或还没定下来的事。已经知道的东西写进文档，issue 里放链接。
- issue 都提在这个仓库里，SDK fork 的问题也提在这里：那边没有开 issue。
- 标题是 `[领域] 组件: 主题`，用英文写成 `[area] component: subject`。
  - 领域是 `hardware`、`software` 或 `docs`。
  - 组件是涉及的那个部分，用仓库里自己的叫法：`baseboard`、`enclosure`、`bringup`；`daemon`、`agent`、`web`、`update`、`image`、`build`。
  - 主题说的是哪里不对或缺了什么，不是该怎么办。
  - 例如：`[hardware] baseboard: VIN reads 0.3 to 0.4 V above the expected value`。
- 正文写：看到了什么，带上数字；已经知道什么，带上写在哪里的链接；怎样才能把它定下来。
- 一个 issue 只讲一件事，用英文写。公开仓库里不该写的东西，这里同样不写。
