# 测试、开关及边界

## 离线
`python apply_patches.py native MCVR` / `python apply_patches.py java Radiance` 校验锁定的上游文件与补丁哈希；`--apply` 才写入。逆向校验和还原可以使用 `--reverse --apply`，仅适用于未再改动的已补丁树。
`python run_synthetic_tests.py MCVR` 使用 C++20 编译器运行合成 fixture；可尝试 `--sanitize`。测试中纯函数/局部逻辑与提取片段不同于完整 Vulkan renderer、JVM 或网络联机。fixture 不使用个人运行日志、游戏存档或视觉资源。

## 配置开关
原生环境变量（具体默认值、有效范围以补丁内判定为准，启动前设定；不推荐改动多项做同时基准）：
- `MCVR_R43_RR_GUIDE_FUSION`：RR guide 合并路径；格式、分辨率、别名守护，支持关闭。
- `MCVR_R42_CHUNK_ADDRESS_REUSE`：地址后缀缓存，要求 shader 的 `r42_readonly_chunk_address_suffix_v1` 能力声明；不能擅自给第三方包声明。
- `MCVR_R43_POST_COPY_REUSE`：post copy 复用，要求 `r43_repeatable_post_scene_copy_v1` 能力；本包只提供对锁定公开 Advanced 的可选声明。
- `MCVR_R42_ENTITY_SHRINK`、`MCVR_R43_IDLE_STAGING`：实体容量/闲置 staging 回收。
- `MCVR_R40_TIMINGS`、`MCVR_R42_GPU_STAGES`、`MCVR_R42_MEMORY`：原生计时/阶段/内存诊断。诊断本身也有成本。
- `MCVR_R42_CHUNK_ADDRESS_DIAGNOSTICS`、`MCVR_R43_POST_COPY_DIAGNOSTICS`：细分调试。
- Java JVM 参数 `-Dradiance.r42.memory=true`：PBR 资源生命周期计量。

以上源码并非完整私有客户端构建的直接替代包；针对 DH 新 packed JNI 接口和专用 section handoff shader 需要匹配且授权的客户端/消费端实现，这里不提供专有消费端。默认无能力声明须走保守路径。原生 fullgrid 需明确的 `dh_section_handoff_fullgrid_v1` 消费端约定；这里没有给任意光影包增加它。不要同时安装非兼容二进制。

## 硬件验证建议（尚未完成）
1. 完整原始上游依赖及锁定补丁构建；使用干净单独游戏目录，分别测试无 DH、DH、RR、NRD、普通资源包/PBR 的组合及窗口/全屏切换。
2. 同一存档、位置、视角、时间、固定分辨率、相同档位、同驱动；关闭 FG。记录真实帧时间 P50/P95/P99、CPU 各阶段排队/等待与 GPU retired slot，区分 inclusive 计数与独占时间，不相加重叠时间。
3. 长时间移动、跨维度、区块重建、资源包 reload、退出世界、动态实体；对比 RSS/private commit、Java heap、VMA committed/used、VRAM resident 与预算，不能把 RAM 和 VRAM 相加。确认回收无卡顿和生命周期错误。
4. 检查近景/LOD 交换、完整真实几何、昼夜、室内窗光、半透明、水面、PBR、动态模型，检验逻辑无回归。若功能缺失/崩溃/画质变化先关闭可选路径回归，不宣称性能达标。

无 RTX 实机、无完整公共组合构建和光影画面对照的情况下，禁止外推具体 FPS、GB 或视觉等价百分比。本仓不提供游戏下载。
