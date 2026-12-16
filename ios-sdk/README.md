# iOS SDK 1.0.1

此入口同时构建 Model 和 Slicing 的 arm64 真机及模拟器动态库，最低 iOS 15。
原 Android 入口及其默认选项保持不变。iOS profile 强制打开实际多材料三角化、
纹理制造导入、模型修复、严格 CGAL 检查和区域选择；不以精简配置编译成功冒充能力对齐。
稳定 C ABI 外的符号隐藏；Boost、TBB、图像编解码等依赖静态链接，不依赖桌面安装目录。
完整桌面 IGL/CORE 布尔修复链仍不在本 profile 中，实际 capability 应作为消费契约。

安装 Xcode、CMake、Ninja、Python 3.12+，在提交后的源码树运行：

```sh
python3.12 ios-sdk/build.py --cache /absolute/external/ios-sdk-build --jobs 4
```

`--git-database /absolute/existing/OrcaSlicer/.git` 可复用已存在的外部输入源码对象；
`--archive-cache /absolute/download-cache` 可重复指定，只有 SHA-256 完全匹配的归档才会使用。
外部 resolver 仍按 `cmake/sdk-external-inputs.lock.json` 验证共享输入。
其余 13 项依赖版本及摘要直接读原 CMake pins，不另立可漂移版本表。
源码、解压树、构建树及完整 evidence 全在外部 cache 中；不得复制进移动分发或本源码树。
使用 `--allow-dirty` 的结果标记为 developmentOnly，不能作为发行来源证明。

每个平台保留独立 build 目录，生成原始 dylib 和包含源码 commit/tree、依赖 pins、
raw SHA 的 `ios-build-receipt-*.json`。Model 自报版本、Slicing 引擎版本、C ABI 版本
与 SDK 发行版本分别记录，不能通过重命名自报版本掩盖源码差异。

移动仓库的 `tool/package_ios_sdk.py` 消费两个平台的原始库，检查平台、ARM64、源码版本、
动态依赖并 strip、签名、生成 XCFramework、公开头文件、法律文本和严格文件清单。
先在候选目录打包成功，再按精确 hash 替换；不携带 raw、构建日志、源码或依赖归档。
Xcode 嵌入后生成由最终应用签名保护的运行字节凭证，Swift 同时验证符号加载路径及文件字节。

编译、公开接口运行测试、应用桥接、真机业务与实物打印分别验收。
模拟器运行不替代真机，Android 的批准不适用于新的 iOS runtime profile。

2026-12-16 受测源码为 `6688671389a5301a185fc9455f4dac7fd6eec65f`，tree
`4d4a4c830bc05640860b49d271f85202e151a1b0`。正式 clean 入口完成两个平台后再次执行，
四个 raw 库 SHA 全部相同；构建后重新核对固定输入和源码身份再签发 receipt。
完整构建/重复构建证据在生产者仓外任务目录；移动分发仅携带小凭证。
移动应用已集成候选并通过定向模拟器接口测试，仍需独立 runtime review/QA、真机签名及
完整 GUI/实物打印验收。包装版本 1.0.1 不改 Model 的真实自报版本或 ABI；
移动应用的 Release/Profile 门禁不能通过复用 Android 旧批准解除。
