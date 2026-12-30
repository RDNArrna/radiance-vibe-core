# Radiance Vibe Core（公开源码候选）

> **全程 Vibe Coding / AI 协作开发。** 这是 Minecraft-Radiance 的非官方通用性能、资源管理及兼容性实验补丁。不是 ITRP、Radiance、Minecraft 或 NVIDIA 官方作品。AI 主导分析、代码生成和回归验证，不表示上游作者认可或代码已完成生产级测试。

## 本仓做什么

- **GPU**：RR guide 合并调度的格式/尺寸/别名检查及回退；仅对明确声明重复拷贝无副作用的 shader pack 启用 post-scene copy 复用；保持光照和采样规则。
- **CPU**：同序动态实体历史匹配、区块地址缓存复用、动态区块记录搬运去重；保留失效条件、逻辑与调试入口。
- **内存**：staging 容量与闲置回收、实体高水位回落、PBR 辅助纹理生命周期、显存/进程内存诊断；分别统计 RAM 与 VRAM。并非通过降低材质分辨率节省内存。
- **DH（Distant Horizons）**：通用真实区块与 LOD 交接、原生几何资源生命周期及 packed vertex 原生解码接口。复杂功能取决于匹配的客户端/Shader Pack 协议，公开组合**不宣称完整适配 DH，也不宣称修复所有 LOD 问题**。

这是源码补丁，不是整合包，不含私有 ITRP shader（含依赖私有 shader 的局部光源邻域加速）、视觉公式移植、第三方收费材质、MTR 专属桥接、任何 JAR/DLL/SPIR-V、日志、个人环境信息或凭证。原私有版本历史 Java 桥接的完整可授权源码未核实，因此不随本包发布。仅可选、具备原始公开版本校验的 Advanced 拷贝声明随附。没有将私有 shader 改名或混入公开成品。

## 源码锁定与复现

| 上游 | 精确提交 | 许可 |
| --- | --- | --- |
| [MCVR](https://github.com/Minecraft-Radiance/MCVR/tree/6719d74e48e9073b5462a60b8779430150e36070) | `6719d74e48e9073b5462a60b8779430150e36070` | GPL v3 为主，明确列出的 Apache/MIT 例外保留 |
| [Radiance](https://github.com/Minecraft-Radiance/Radiance/tree/fd9ebe696dfa388f5bfe1d67c94657d7a3a2927a) | `fd9ebe696dfa388f5bfe1d67c94657d7a3a2927a` | GPL v3 |

准备 Py3、Git 和两个上游干净 checkout（子模块、构建工具及运行库按上游文档取得）。**不要覆盖当前可玩的安装。** 以下只校验或修改源码，不会自动联网、编译或部署：

```sh
git -c core.autocrlf=false clone https://github.com/Minecraft-Radiance/MCVR.git MCVR
git -c core.autocrlf=false -C MCVR checkout 6719d74e48e9073b5462a60b8779430150e36070
git -c core.autocrlf=false clone https://github.com/Minecraft-Radiance/Radiance.git Radiance
git -c core.autocrlf=false -C Radiance checkout fd9ebe696dfa388f5bfe1d67c94657d7a3a2927a
python apply_patches.py native MCVR
python apply_patches.py native MCVR --apply
python apply_patches.py java Radiance
python apply_patches.py java Radiance --apply
python run_synthetic_tests.py MCVR
```

补丁检查不仅检查上下文，还校验涉及路径的原始及目标 SHA-256。可选公开 Advanced 标记：在第一次 native 校验与 apply 时同时加 `--advanced-post-copy`，只适用于文件哈希一致的原始公开 Advanced copy shader；**不要复制标记到未经验证的光影包**。还原：相同参数追加 `--reverse --apply`（使用相同 optional 选择）。若源码不匹配则停止，单独维护新版本；不要强行应用。

需要构建时按照这两个锁定提交中上游的 README/CMake/Gradle 说明（本包不自动构建）。Java 1.21.1 NeoForge 对应 Java 21；MCVR 要求 C++23、Vulkan SDK shader 工具和 CMake。在 MCVR 处按上游说明初始化锁定子模块 `git submodule update --init --recursive`，可与 [公开子模块锁定表](mcvr-submodule-lock.txt) 比对。先在 Radiance checkout 生成 JNI 头：`gradlew.bat compileJava -PradianceUiBackend=opengl`（Linux 使用 `./gradlew`），之后按照 [MCVR 上游构建说明](https://github.com/Minecraft-Radiance/MCVR/blob/6719d74e48e9073b5462a60b8779430150e36070/README.md) 指向该 Java 项目。这里不提供可安装二进制，原始上游依赖的许可由其各自条款决定。

## 独立开关与回归

详见 [TESTING](TESTING.zh-CN.md) 和 [本次公开候选验证结果](VALIDATION.zh-CN.md)。不使用帧生成冒充实际帧率。无同场景分辨率、RR 档位及 RTX 运行证据时，不声称 FPS 提升、内存降低具体 GB 或画面等价。完整系统构建及 Windows 硬件验证仍必须进行；合成测试通过不是 Vulkan/NeoForge/RTX 游戏实测。 

公开的关联背景（非相同版本的 bug 证明或移植来源）：[Radiance #296](https://github.com/Minecraft-Radiance/Radiance/issues/296) 是 1.20.1 Forge 与 DH 3.3.3 兼容报告；[第三方 Radiante #28](https://github.com/Gabrieli2806/Radiante/issues/28) 讨论远近 tile 交接和内存成本，提出新几何就绪后切换的方向。这里的实现独立审查，并不表示这些 Issue 已修复或两者是同一故障。

## 许可及来源

GPL 衍生部分按 GNU GPL v3：保留上游著作权、许可和免责声明；公开修改源及必要构建信息。详见 [完整 GPL](LICENSE)、[原始 MCVR 许可和例外](licenses/MCVR-LICENSE.md)、[原始 Radiance 许可](licenses/Radiance-LICENCE) 与 [第三方说明](NOTICE-THIRD-PARTY.zh-CN.md)。不包含也不授权第三方非 GPL 内容。单独审查运行库、Mod、资源包或未来二进制分发条件。无任何官方背书、无质量保证，使用者自行备份和承担实验风险。
