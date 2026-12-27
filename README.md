# 王权骰铸漫威版 · GitHub Pages 发布文件

**[进入游戏](https://purepignose.github.io/dice_throne_marvel/)** · [查看源码](https://github.com/purepignose/dice_throne_marvel/tree/main) · [构建与发布说明](https://github.com/purepignose/dice_throne_marvel/blob/main/web/README.md)

本分支由 GitHub Pages 从根目录发布。浏览器打开游戏后可创建房间、加入朋友的房间、单人练习或同机双窗口试玩。邀请好友时，请私下分享 8 位房间号或邀请链接。

## 维护站点

- 在 `main` 修改源码并运行 `python web/build.py`。在本地预览和测试通过后，将 `web/dist/` 中的内容同步到本分支根目录，保留本说明和 `.nojekyll`。
- `index.html` 是入口，`game.js` 与 `game.wasm` 应来自同一次构建。`art.json` 对应 `assets/` 中的图片资源。
- 提交发布前检查差异，避免包含工具链、测试截图和本地日志。发布后用两个浏览器窗口验证建房、加入与停骰。
- 本地预览可在此目录运行 `python -m http.server 8123 --bind 127.0.0.1`，访问 [本地站点](http://127.0.0.1:8123/)。直接双击 HTML 可能无法加载 WebAssembly。

原始 Windows 局域网客户端保存在 [master](https://github.com/purepignose/dice_throne_marvel/tree/master)。
