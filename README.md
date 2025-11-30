# UltraHDR Merge / ultrahdr_oneclick

一个基于 [libultrahdr](https://github.com/google/libultrahdr) 的小工具：读取一张 UltraHDR（HDR 意图）JPEG 和一张 SDR JPEG，在内存中解码/重建，输出新的 UltraHDR JPEG。默认配置与 `ultrahdr_conversion.md` 中的流程保持一致（HDR RGBA1010102 + PQ，SDR 视为 P3/sRGB，gain map 单通道、质量 95、目标峰值 10000 nits）。

## 预置与依赖
- CMake ≥ 3.16、支持 C++17 的编译器、Git。
- `libultrahdr` 由 `CPM.cmake` 自动获取，可通过 CMake 变量覆盖来源：
  - `-DLIBULTRAHDR_SOURCE_DIR=/path/to/libultrahdr` 使用本地仓库。
  - `-DLIBULTRAHDR_GIT_REPO=...` / `-DLIBULTRAHDR_GIT_TAG=...` 自定义远程与分支。
  - `-DUHDR_MAX_DIMENSION=65500` 调整 libultrahdr 的尺寸上限。

## 构建
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```
产物 `build/ultrahdr_oneclick`（或 Windows 下的 `.exe`）。

## 使用
```bash
./build/ultrahdr_oneclick --hdr <uhdr_jpeg> --sdr <sdr_jpeg> \
  [--out ultrahdr_oneclick_out.jpg] [--base-q 95] [--gm-q 95] \
  [--scale 1] [--mc]
```
- `--hdr`：UltraHDR JPEG（HDR 意图），将解码为 RGBA1010102 + PQ。
- `--sdr`：SDR 基图 JPEG，假定色域 Display P3、sRGB 传输。
- `--out`：输出路径，默认 `ultrahdr_oneclick_out.jpg`。
- `--base-q` / `--gm-q`：基图 / gain map JPEG 质量。
- `--scale`：gain map 缩放因子，1 表示不降采样。
- `--mc`：使用多通道 gain map（默认单通道）。

默认编码会设置：
- `UHDR_USAGE_BEST_QUALITY` 预设，输出格式 JPEG。
- gain map gamma 1.0，目标峰值亮度 10000 nits。
- 如果 HDR 原图色域/传输未标注，则落到 Display P3 + PQ，全幅度。

## 典型流程
- 快速合成：直接运行上面的命令行，得到新的 UltraHDR JPEG。
- 更复杂的逐步转换可参考 `ultrahdr_conversion.md`，其中给出了在 WSL 下用 `ultrahdr_app` + `ffmpeg` 手动解码/编码的例子。

## 目录速览
- `src/ultrahdr_oneclick.cpp`：主程序，包含参数解析与编码流水。
- `CMakeLists.txt`：依赖拉取和可执行产物定义。
- `ultrahdr_conversion.md`：现有的手动转换步骤备忘。
