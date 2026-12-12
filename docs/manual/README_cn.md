# MotionSense 手册

[English](README.md) | 简体中文

[docs](../README_cn.md)

最后编辑：2026-12-13

要敲什么命令、按什么顺序：构建并烧录镜像，只构建应用，buildroot 的配置改了之后该做什么，怎么连接板子，怎么往运行中的板子上推文件，怎么用升级包升级它，怎么发布。构建的原理和 SDK 的结构在 [`build/`](../build/README_cn.md) 里。

## 索引

| 文档 | 讲什么 |
|---|---|
| [构建并烧录镜像](build-and-flash_cn.md) | 从克隆仓库到刷好一块板子 |
| [仅构建应用](build-the-app_cn.md) | 不构建镜像，只构建两个程序：在 SDK 里，或者单独构建 |
| [改了 buildroot 配置之后](buildroot-changes_cn.md) | 已经构建过的目录树还需要手工做什么 |
| [连接](connections_cn.md) | 网口、USB 和串口，各自用来做什么 |
| [通过 adb 推送到运行中的开发板](push-to-a-board_cn.md) | `ms` 的各个命令，怎么确认推送成功，怎么只重刷应用 |
| [升级运行中的板子](update-a-board_cn.md) | 做升级包、发过去、检查结果 |
| [把容器当工具箱](containers_cn.md) | 从 devcontainer 或一次性镜像里拿工具用，不必装到主机上 |
| [发布](releasing_cn.md) | 把一次完成的构建装配成发布包 |
| [博客站点](blog-site_cn.md) | `docs/blog/` 怎么发布到 GitHub Pages，怎么在本地构建 |
