# Agents Guide

- 目标：`ultrahdr_oneclick` 读取 UltraHDR JPEG（HDR 意图）和一张 SDR JPEG，按默认参数重新编码为新的 UltraHDR JPEG，全部在内存中完成。
- 关键文件：`src/ultrahdr_oneclick.cpp`（参数解析、色彩假设、编码设置），`CMakeLists.txt`（依赖与构建配置），`ultrahdr_conversion.md`（更底层的手动转换流程参考）。
- 构建：`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`，然后 `cmake --build build -j`；libultrahdr 由 CPM 自动拉取，可用 `LIBULTRAHDR_SOURCE_DIR`/`LIBULTRAHDR_GIT_TAG` 覆盖。
- 运行核查：`./build/ultrahdr_oneclick --hdr <uhdr_hdr.jpg> --sdr <sdr.jpg> [--out out.jpg] [--base-q 95] [--gm-q 95] [--scale 1] [--mc]`。确认两张输入尺寸一致且为偶数（libultrahdr 的要求），输出路径可写。
- 默认色彩假设：HDR 解码到 RGBA1010102 + PQ，全幅度；若 HDR 源无色域/传输标签，则落到 Display P3 + PQ。SDR 视为 P3 色域 + sRGB 传输；gain map 单通道、质量 95、目标峰值 10000 nits、gamma 1.0，可用 `--mc`/`--scale` 调整。
- 修改注意：保持错误检查 `isOk` 逻辑；新增参数时同步 `usage` 文案；若替换 libultrahdr 版本，留意 `UHDR_MAX_DIMENSION` 和构建选项（禁用 examples/tests/benchmarks/java）。
- 快速验证：输出日志仅有 `Wrote <file>`；若需要检查内容，可用 `file out.jpg` 或用现有 `ultrahdr_app` 重新解码验证 gain map 元数据。
