UltraHDR 转换操作指引（WSL）
===========================

背景：HDR 源是带 gainmap 的 UltraHDR JPG，SDR 源是普通 JPG。两张图尺寸 4672×7008（偶数），SDR 带 P3 ICC，流程已按正确参数写好，不需要额外修坑。

步骤
-----
1) 解码 UltraHDR JPG 得到 HDR 原始 (RGBA1010102, PQ)  
   ```bash
   ./build/ultrahdr_app -m 1 \
     -j "/mnt/c/Users/mgt/Desktop/未命名导出/_KRR4406-2.jpg" \
     -o 2 -O 5 \
     -z /tmp/krr_hdr_rgba1010102.raw
   ```

2) SDR JPG 转 RGBA8888 原始  
   ```bash
   ffmpeg -i "/mnt/c/Users/mgt/Desktop/未命名导出/_KRR4406.jpg" \
     -pix_fmt rgba -f rawvideo /tmp/krr_sdr_rgba.raw
   ```

3) 编码为新的 UltraHDR（HDR 原始 + SDR 压缩，场景 3）  
   ```bash
   ./build/ultrahdr_app -m 0 \
     -p /tmp/krr_hdr_rgba1010102.raw -a 5 \
     -i "/mnt/c/Users/mgt/Desktop/未命名导出/_KRR4406.jpg" \
     -w 4672 -h 7008 \
     -t 2 -o 1 -O 5 \
     -c 1 -C 1 \
     -q 95 -Q 95 -L 10000 -M 0 -s 1 \
     -z /tmp/krr_ultrahdr.jpg
   ```

关键参数速览
-------------
- `-m 0/1` 编码/解码模式。
- `-p/-a` HDR 原始路径与格式（5=RGBA1010102）。
- `-i` SDR 压缩输入；`-w/-h` 两路一致且偶数。
- `-t` HDR 输入 TF：2=PQ，1=HLG。
- `-c/-C` SDR/HDR 色域：本例都用 1（P3），与输入 ICC 匹配。
- `-o/-O` 输出 HDR 意图 TF/格式：示例 HLG + RGBA1010102。
- `-q/-Q` SDR 基图/gainmap JPEG 质量。
- `-L` 目标峰值亮度（nits）；`-M` 多通道 gainmap 开关（0 单通道，1 多通道）。
- `-s` gainmap 缩放因子，范围 (0,128]，不降采样用 1。
- `-z` 输出路径。

结果
-----
- 输出：`/tmp/krr_ultrahdr.jpg`，可从 `/tmp` 拷回 Windows。
