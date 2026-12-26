# 漫威骰斗网页版

## 本地试玩

拿到预览压缩包后先完整解压。Windows 双击 `preview.cmd`，其他平台用 Python 3.9 或更高版本运行 `python preview.py`。服务只监听本机，关闭终端即可结束。浏览器需要通过 HTTP 或 HTTPS 加载 WebAssembly，请勿直接双击 HTML。

- 单人练习可以选择电脑对手。电脑采用仓库的测试策略，适合熟悉流程。
- 同机双窗口会打开另一个标签页。两页通过 BroadcastChannel 传输，请允许本站打开新窗口。
- 异地对战需要双方各自打开相同版本。房主选择「创建对战」并生成邀请码，朋友选择「加入对战」并粘贴邀请码。朋友把生成的回执码发回给房主，房主粘贴并确认连接。交换期间保持两页打开。
- 对战页面按空格一次停骰，Tab 切换面板，M 静音，F8 切换动效，Esc 关闭弹窗。手机建议横屏，悬停预览更适合鼠标。

连接码包含建立连接所需的网络信息，只发给信任的玩家。生成连接码时默认通过 Google STUN 查询公网地址，可取消勾选。没有独立的信令服务器、TURN 中继或断线重连。部分网络无法直连。房主掌握完整局面，适用于熟人对战。网页客户端和 Windows TCP 客户端使用不同传输协议，不能混连。

## 从源码构建

在项目根目录执行。需激活 Emscripten 4.0.20，并在 Python 环境内安装 Pillow。

```sh
python -m pip install "Pillow>=11,<14"
python web/build.py
python web/preview.py
```

只编译 C++ 可加 `--code`，只转换资源可加 `--assets`。构建完成后用 `python web/build.py --package` 生成预览包。生成的 `web/dist` 可由任意支持 WebAssembly 的静态服务器托管。图片用 WebP 按需加载，裁切仍使用原图坐标。清理旧输出时只需处理 web 下的 dist 和 .build。

构建脚本复制 src 到临时目录，保留游戏规则、八位英雄实现、卡牌、选人、UI 和动画。它只在临时副本替换 main.cpp 与 net.h。web/SFML 适配当前界面用到的图形和音频接口，浏览器通过 Canvas 2D 和 Web Audio 绘制和播放。桌面项目仍由原 build.cmd 构建，未引入网页依赖。

## 浏览器验收

安装 Playwright 和 Chrome 并启动服务器。以实际地址设置 GAME_URL，默认端口为 8123。以下为 PowerShell 示例。

```powershell
$env:GAME_URL = "http://127.0.0.1:8123/"
$env:FULL_MATCH = "1"
$env:ALL_HEROES = "1"
node web/smoke.cjs
```

测试使用两个独立浏览器上下文，关闭外部 STUN 后交换真实 WebRTC 邀请和回执，比较手动停骰与锁骰重投后的公开局面，另验同机双窗口。FULL_MATCH 通过 Canvas 坐标驱动到终局，ALL_HEROES 检查八位英雄的单人选人、面板和介绍卡。此测试没有跨公网或模拟不同 NAT。

## GitHub Pages

`.github/workflows/web.yml` 在推送 web 分支时构建静态站点。发布步骤默认关闭。准备公开发布时，先确认素材的公开使用权限，在仓库 Pages 设置中选择 GitHub Actions，允许 web 分支向 github-pages 环境部署，设置仓库变量 WEB_PUBLISH 为 true，再触发构建。不要将 .emsdk、.build、dist 或预览包提交到仓库。
