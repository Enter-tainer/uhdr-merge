/*
 * Simple in-memory helper: take an UltraHDR JPEG (HDR intent) and an SDR JPEG,
 * decode/encode fully in-memory, and emit a new UltraHDR JPEG.
 *
 * Defaults mirror ultrahdr_conversion.md:
 * - HDR output from decode: RGBA1010102 PQ
 * - SDR input: JPEG, Display P3, sRGB transfer
 * - Gain map scale 1, single-channel, base/gain qualities 95, target peak 10000 nits
 */

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "ultrahdr_api.h"

namespace {

struct Args {
  std::string hdr_uhdr_path;
  std::string sdr_path;
  std::string out_path = "ultrahdr_oneclick_out.jpg";
  int base_quality = 95;
  int gainmap_quality = 95;
  int gainmap_scale = 1;
  bool multichannel_gainmap = false;
};

bool loadFile(const std::string& path, std::vector<uint8_t>& data) {
  std::ifstream ifs(path, std::ios::binary | std::ios::ate);
  if (!ifs.good()) return false;
  std::streamsize size = ifs.tellg();
  ifs.seekg(0, std::ios::beg);
  data.resize(static_cast<size_t>(size));
  ifs.read(reinterpret_cast<char*>(data.data()), size);
  return ifs.good();
}

void usage(const char* prog) {
  std::cerr << "ultrahdr_oneclick - in-memory UltraHDR remix\n"
            << "Usage:\n"
            << "  " << prog
            << " --hdr <uhdr_jpeg> --sdr <sdr_jpeg> [--out <file>] [--base-q 95] [--gm-q 95]\n"
            << "Options:\n"
            << "  --hdr      UltraHDR JPEG to decode as HDR intent.\n"
            << "  --sdr      SDR JPEG (base) to merge.\n"
            << "  --out      Output UltraHDR JPEG path (default ultrahdr_oneclick_out.jpg).\n"
            << "  --base-q   Base JPEG quality (default 95).\n"
            << "  --gm-q     Gain map JPEG quality (default 95).\n"
            << "  --scale    Gain map downscale factor (default 1 = full res).\n"
            << "  --mc       Enable multi-channel gain map (default off).\n";
}

bool parseArgs(int argc, char** argv, Args& args) {
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--hdr" && i + 1 < argc) {
      args.hdr_uhdr_path = argv[++i];
    } else if (a == "--sdr" && i + 1 < argc) {
      args.sdr_path = argv[++i];
    } else if (a == "--out" && i + 1 < argc) {
      args.out_path = argv[++i];
    } else if (a == "--base-q" && i + 1 < argc) {
      args.base_quality = std::atoi(argv[++i]);
    } else if (a == "--gm-q" && i + 1 < argc) {
      args.gainmap_quality = std::atoi(argv[++i]);
    } else if (a == "--scale" && i + 1 < argc) {
      args.gainmap_scale = std::atoi(argv[++i]);
    } else if (a == "--mc") {
      args.multichannel_gainmap = true;
    } else {
      usage(argv[0]);
      return false;
    }
  }
  if (args.hdr_uhdr_path.empty() || args.sdr_path.empty()) {
    usage(argv[0]);
    return false;
  }
  return true;
}

bool writeFile(const std::string& path, const uhdr_compressed_image_t* img) {
  std::ofstream ofs(path, std::ios::binary);
  if (!ofs.good()) return false;
  ofs.write(reinterpret_cast<const char*>(img->data), static_cast<std::streamsize>(img->data_sz));
  return ofs.good();
}

bool isOk(const uhdr_error_info_t& err, const char* where) {
  if (err.error_code == UHDR_CODEC_OK) return true;
  std::cerr << where << " failed: ";
  if (err.has_detail) {
    std::cerr << err.detail << std::endl;
  } else {
    std::cerr << err.error_code << std::endl;
  }
  return false;
}

}  // namespace

int main(int argc, char** argv) {
  Args args;
  if (!parseArgs(argc, argv, args)) return 1;

  std::vector<uint8_t> hdr_bytes;
  std::vector<uint8_t> sdr_bytes;
  if (!loadFile(args.hdr_uhdr_path, hdr_bytes)) {
    std::cerr << "Failed to read HDR UltraHDR file: " << args.hdr_uhdr_path << std::endl;
    return 1;
  }
  if (!loadFile(args.sdr_path, sdr_bytes)) {
    std::cerr << "Failed to read SDR JPEG file: " << args.sdr_path << std::endl;
    return 1;
  }

  uhdr_codec_private_t* dec = uhdr_create_decoder();
  if (!dec) {
    std::cerr << "Failed to create decoder" << std::endl;
    return 1;
  }
  uhdr_compressed_image_t hdr_comp{};
  hdr_comp.data = hdr_bytes.data();
  hdr_comp.data_sz = hdr_bytes.size();
  hdr_comp.capacity = hdr_bytes.size();
  hdr_comp.cg = UHDR_CG_UNSPECIFIED;
  hdr_comp.ct = UHDR_CT_UNSPECIFIED;
  hdr_comp.range = UHDR_CR_UNSPECIFIED;

  if (!isOk(uhdr_dec_set_image(dec, &hdr_comp), "uhdr_dec_set_image") ||
      !isOk(uhdr_dec_set_out_img_format(dec, UHDR_IMG_FMT_32bppRGBA1010102),
            "uhdr_dec_set_out_img_format") ||
      !isOk(uhdr_dec_set_out_color_transfer(dec, UHDR_CT_PQ),
            "uhdr_dec_set_out_color_transfer") ||
      !isOk(uhdr_decode(dec), "uhdr_decode")) {
    uhdr_release_decoder(dec);
    return 1;
  }

  uhdr_raw_image_t* hdr_raw = uhdr_get_decoded_image(dec);
  if (!hdr_raw) {
    std::cerr << "Decode returned null HDR image" << std::endl;
    uhdr_release_decoder(dec);
    return 1;
  }

  uhdr_raw_image_t hdr_raw_copy = *hdr_raw;
  hdr_raw_copy.range = UHDR_CR_FULL_RANGE;
  if (hdr_raw_copy.cg == UHDR_CG_UNSPECIFIED) {
    hdr_raw_copy.cg = UHDR_CG_DISPLAY_P3;
  }
  if (hdr_raw_copy.ct == UHDR_CT_UNSPECIFIED) {
    hdr_raw_copy.ct = UHDR_CT_PQ;
  }

  uhdr_codec_private_t* enc = uhdr_create_encoder();
  if (!enc) {
    std::cerr << "Failed to create encoder" << std::endl;
    uhdr_release_decoder(dec);
    return 1;
  }

  if (!isOk(uhdr_enc_set_raw_image(enc, &hdr_raw_copy, UHDR_HDR_IMG),
            "uhdr_enc_set_raw_image(HDR)")) {
    uhdr_release_encoder(enc);
    uhdr_release_decoder(dec);
    return 1;
  }

  uhdr_compressed_image_t sdr_comp{};
  sdr_comp.data = sdr_bytes.data();
  sdr_comp.data_sz = sdr_bytes.size();
  sdr_comp.capacity = sdr_bytes.size();
  sdr_comp.cg = UHDR_CG_DISPLAY_P3;
  sdr_comp.ct = UHDR_CT_SRGB;
  sdr_comp.range = UHDR_CR_FULL_RANGE;

  if (!isOk(uhdr_enc_set_compressed_image(enc, &sdr_comp, UHDR_SDR_IMG),
            "uhdr_enc_set_compressed_image(SDR)")) {
    uhdr_release_encoder(enc);
    uhdr_release_decoder(dec);
    return 1;
  }

  if (!isOk(uhdr_enc_set_quality(enc, args.base_quality, UHDR_BASE_IMG),
            "uhdr_enc_set_quality(base)") ||
      !isOk(uhdr_enc_set_quality(enc, args.gainmap_quality, UHDR_GAIN_MAP_IMG),
            "uhdr_enc_set_quality(gm)") ||
      !isOk(uhdr_enc_set_gainmap_scale_factor(enc, args.gainmap_scale),
            "uhdr_enc_set_gainmap_scale_factor") ||
      !isOk(uhdr_enc_set_using_multi_channel_gainmap(enc, args.multichannel_gainmap ? 1 : 0),
            "uhdr_enc_set_using_multi_channel_gainmap") ||
      !isOk(uhdr_enc_set_gainmap_gamma(enc, 1.0f), "uhdr_enc_set_gainmap_gamma") ||
      !isOk(uhdr_enc_set_target_display_peak_brightness(enc, 10000.0f),
            "uhdr_enc_set_target_display_peak_brightness") ||
      !isOk(uhdr_enc_set_output_format(enc, UHDR_CODEC_JPG), "uhdr_enc_set_output_format") ||
      !isOk(uhdr_enc_set_preset(enc, UHDR_USAGE_BEST_QUALITY), "uhdr_enc_set_preset") ||
      !isOk(uhdr_encode(enc), "uhdr_encode")) {
    uhdr_release_encoder(enc);
    uhdr_release_decoder(dec);
    return 1;
  }

  uhdr_compressed_image_t* out = uhdr_get_encoded_stream(enc);
  if (!out) {
    std::cerr << "Encode returned null output" << std::endl;
    uhdr_release_encoder(enc);
    uhdr_release_decoder(dec);
    return 1;
  }

  bool ok = writeFile(args.out_path, out);
  uhdr_release_encoder(enc);
  uhdr_release_decoder(dec);

  if (!ok) {
    std::cerr << "Failed to write output file: " << args.out_path << std::endl;
    return 1;
  }

  std::cout << "Wrote " << args.out_path << std::endl;
  return 0;
}
