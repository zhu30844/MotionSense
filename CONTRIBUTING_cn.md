# 参与 MotionSense

[English](CONTRIBUTING.md) | 简体中文

最后编辑：2026-12-20

怎样提交改动，怎样报告问题。大部分规矩就是 [`AGENTS_cn.md`](AGENTS_cn.md) 给 AI 代理定的那些，对人同样适用；另有几条只对人说。这一页是写给人看的简要版，其余的在那份文件里。

## 开始之前

- MotionSense 是一个学习项目。它[不是什么](README_cn.md#适用范围)，README 里写了。
- 哪个文件夹放什么，见 [`docs/README_cn.md`](docs/README_cn.md)。
- 板级配置、设备树和 devcontainer 在 [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) 里，本仓库是它的一个 submodule。改这些东西，pull request 开在那边。

## 提交改动

- 在分支上干活，开 pull request；没有这个仓库的推送权限，就在你自己的 fork 里开分支。`main` 不接受推送：规则集会拒绝。
- 一个 pull request 只讲一件事。
- 在说明里写改了什么、检查了什么、结果如何。没跑的东西要说没跑，比如手头没有板子。
- pull request 一律用 squash 合并，由仓库的主人来合并。
- 一路上查明的东西也是改动的一部分，写进文档，放在同一个 pull request 里，或者紧跟着的下一个。花了时间才弄清的 bug 是 `docs/devnotes/` 里的一行；不值得单独写成文章、但开发者得心里有数的东西，也放这里。产品必须做到什么，写在 `docs/requirements/`；整体分成哪些部分，写在 `docs/architecture/`。我们自己的某个部分怎么工作，写在 `docs/design/`；要敲什么命令，写在 `docs/manual/`。
- SDK 的坑写成 `docs/blog/` 里的文章，好帮到别人。故事和折腾的过程一定在 `docs/blog/` 里，注释只客观描述代码。

## 报告问题

issue 用来记还没做完或还没定下来的事，给合作者（包括 AI）提供讨论空间。讨论出结论后写进文档，issue 里放链接。issue 都提在这个仓库里，SDK fork 的问题也提在这里：那边没有开 issue。

- 先看 [`docs/devnotes/`](docs/devnotes/README_cn.md)：bug 在那里按症状列出，有些看起来像别的问题。
- 标题是 `[领域] 组件: 主题`，用英文写成 `[area] component: subject`。领域是 `hardware`、`software` 或 `docs`。组件是涉及的那个部分：`baseboard`、`enclosure`、`bringup`；`daemon`、`agent`、`web`、`update`、`image`、`build`。主题说的是哪里不对或缺了什么，不是该怎么办。例如：`[hardware] baseboard: VIN reads 0.3 to 0.4 V above the expected value`。
- 正文写：看到了什么，带上数字；已经知道什么，带上写在哪里的链接；怎样才能把它定下来。
- 一个 issue 只讲一件事，用英文写。

## 构建和试用

程序在 SDK fork 里构建，用它的 devcontainer。要敲的命令在 [`docs/manual/`](docs/manual/README_cn.md) 里：[从克隆到烧好的板子](docs/manual/build-and-flash_cn.md)、[不做镜像，只构建两个程序](docs/manual/build-the-app_cn.md)、[往正在运行的板子上推](docs/manual/push-to-a-board_cn.md)。

没有板子时，`./ms sim` 会把模拟器和前端的开发服务器一起跑起来：跑的是真的守护进程和真的 agent，产出的数据是板子上的格式。它是为了不用板子也能做前端。

开 pull request 之前，运行和这次改动有关的检查：

```bash
# 文档：路径、链接、锚点、中英文配对、索引
python3 -I -B .claude/skills/path-references/scripts/check.py

# Go agent 的测试
(cd agent && CGO_ENABLED=0 go test ./...)
```

## 文档

- 每份文档都是一对：一份英文，旁边一份文件名以 `_cn` 结尾的简体中文。两份在同一次改动里一起改，两个日期行都改成当天。
- 新增文档时，在它所在文件夹的 README 的索引里加上它的那一行，中英文都加。
- 上面那个检查会报出：两份对不上的文档，指向空处的链接，没有列进索引的文档。完整的规矩见 [`AGENTS_cn.md`](AGENTS_cn.md#文档)。

## 代码

- 注释：仅英语，最多一行短的，说代码本身看不出来的事。
- Go agent 构建时不带 cgo。它从不删除文件，也不截断不是它自己写的文件：见 [updates_cn.md](docs/design/updates_cn.md)。
- 模拟器模拟的是流程，不是板子。只是让它更像板子的改动不会被接受。

## 使用 AI

- 代码可以完全用 AI 代理生成，但是作为提交者，你要确定你能理解它、能解释它。你要对它负责。
- AI 代理自己会去读 `AGENTS.md`。
- `docs/blog/` 里由模型写的文章，在日期下面写明这一点。
- AI 爱在注释里讲故事。把这股劲头引到 `docs/blog/` 去：过程写成文章，注释还是只有一行。

## 隐私

两个仓库都是公开的。主机名、网络名、别人网络里的地址、序列号、个人设备的型号、人名和地名都不要写：代码里、文档里、issue 里、pull request 里都一样。镜像本身定死的东西不算隐私，比如板子在 USB 网络上的地址。

README 末尾的致谢不受这一条和其他任何规矩的约束：那是仓库主人写的，只有主人能改。

## 许可证

贡献的内容按它所进入的那一部分的许可证提供：软件是 MIT 许可证，见 [LICENSE](LICENSE)；`hardware/` 里的设计是 CERN Open Hardware Licence Version 2 - Permissive，见 [hardware/LICENSE](hardware/LICENSE)。

别人的东西要在 pull request 里说明是别人的，并在 [docs/third-party/components_cn.md](docs/third-party/components_cn.md) 里加上它的一行：那份文档列出了树里两份许可证都不覆盖的全部内容。
