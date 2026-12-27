# 王权骰铸漫威版 · 网页版

## 在线对战

打开 [GitHub Pages 正式站点](https://purepignose.github.io/dice_throne_marvel/)。房主点「创建房间」，等 8 位数字出现，把房间号或邀请链接发给一位朋友，保持页面打开。对方点「加入房间」输入号码，或打开链接直接确认。双方连接后自动进入选人，房间号停止接受其他玩家。想再玩一局，请重新建房。

房间号是临时加入凭证，先到的客端会占用席位。仅与信任的玩家分享。房主掌握完整局面，不适用于需要防作弊的比赛。网址中 #room= 后的房间号由浏览器读取。页面使用随站点提供的 PeerJS 1.5.5（MIT，见 vendor/peerjs.LICENSE），通过公共 PeerServer 交换连接信息，并使用库默认的 STUN / TURN 配置建立 WebRTC 数据通道。双方连通后断开信令连接。实际连通性取决于网络和公共服务可用性，未配置付费服务、账号或断线续局。

如无法访问公共房间服务，双方都可在建房或加入窗口底部选择手动方式。手动方式不依赖 PeerServer，使用原生 WebRTC。网络阻止 WebRTC 时，该方式也可能失败。

## 本地试玩

拿到预览压缩包后先完整解压。Windows 双击 `preview.cmd`，其他平台用 Python 3.9 或更高版本运行 `python preview.py`。服务只监听本机，关闭终端即可结束。浏览器需要通过 HTTP 或 HTTPS 加载 WebAssembly，请勿直接双击 HTML。

- 单人练习可点击头像或使用方向键选择电脑对手，按回车进入自己的选人界面。再次按回车锁定自己的英雄。
- 同机双窗口会打开另一个标签页。两页通过 BroadcastChannel 传输，请允许本站打开新窗口。
- 手动连接时，房主生成邀请码，朋友粘贴邀请码。朋友把生成的回执码发回给房主，房主粘贴并确认连接。交换期间保持两页打开。
- 对战页面按空格一次停骰，点击头像或按 Tab 切换面板，M 静音，F8 切换动效。按 Esc 或点击窗外收起弹窗。

手动连接码包含建立连接所需的网络信息，只发给信任的玩家。生成连接码时默认通过 Google STUN 查询公网地址，可取消勾选。网页客户端和 Windows TCP 客户端使用不同传输协议，不能混连。

## 预览与复盘

悬停对方的技能宣告、响应牌名或「原技能」一行，可以直接查看对应牌面。对局记录中的放大图标表示该行可预览，技能会按宣告时的升级情况显示。选择防御能力时，移到选项上可以先看触发条件和结算效果，点击才会提交。

打开卡牌或英雄行动，将鼠标移到目标或费用选项上，可查看相应的伤害、CP 或状态变化。随机效果以实际投骰和结算为准。对战中打开「对局记录」，或在胜负画面选择「查看对局记录」，悬停或点击伤害行可查看减伤来源和生命变化。最近 120 条记录保留到离开本局为止。收到终局结果后，即使对方先离开，也可以继续查看战报。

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
node web/desktop.cjs
node web/interaction.cjs
node web/smoke.cjs
```

`desktop.cjs` 检查四种桌面窗口尺寸、150% 缩放、旧邀请链接、键盘选人、鼠标点击和全屏切换。设置 `BROWSER_CHANNEL=msedge` 可使用本机 Edge 复测。

`interaction.cjs` 使用测试局面检查出牌条件、改骰、状态图标、幻象排序、手牌翻页和终局战报。

`smoke.cjs` 使用两个独立浏览器上下文，默认使用公共房间号配对。设置 LINK=1 测邀请链接，ROOM_EDGES=1 测取消和第三人加入，或单独设置 MANUAL=1 测关闭外部 STUN 后的手动配对。测试会比较手动停骰与锁骰重投后的公开局面，另验同机双窗口。FULL_MATCH 通过 Canvas 坐标驱动到终局。REVERSE=1 可交换洛基与奇异博士的房主和客端席位。ALL_HEROES 检查八位英雄的单人选人、面板和介绍卡。此测试没有跨公网或模拟不同 NAT。

## GitHub Pages 发布

正式站点的 Pages 发布源是独立的 gh-pages 分支根目录。发布 web/dist 中的静态文件，不向站点上传源码、工具链或日志。更新时在独立目录检出 gh-pages，复制新构建内容后正常提交推送。当前源码在 `main`，原始 SFML 版在 `master`。同步时保留 `gh-pages` 根目录的 README.md 和 .nojekyll。

.github/workflows/web.yml 保留可选的 Actions 发布路径。该工作流的推送触发分支是 `web`，推送 `main` 不会自动更新线上游戏。当前使用分支发布，无需开启 WEB_PUBLISH。切换到 Actions 前先检查环境允许的分支及发布源，避免两种方式混用。
