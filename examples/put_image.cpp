// Clip Library
// Copyright (c) 2016 David Capello

#include "clip.h"
#include <cstdint>
#include <iostream>
#include <strings.h>

int main(int argc, char** argv) {
  if (argc < 2 || !strcasecmp(argv[1], "rgba")) {
    uint32_t data[] = {
      0xffff0000, 0xff00ff00, 0xff0000ff, 0x7fff0000, 0x7f00ff00, 0x7f0000ff,
    };
    clip::image_spec spec;
    spec.width = 3;
    spec.height = 2;
    spec.bits_per_pixel = 32;
    spec.bytes_per_row = spec.width * 4;
    spec.red_mask = 0xff;
    spec.green_mask = 0xff00;
    spec.blue_mask = 0xff0000;
    spec.alpha_mask = 0xff000000;
    spec.red_shift = 0;
    spec.green_shift = 8;
    spec.blue_shift = 16;
    spec.alpha_shift = 24;
    clip::image img(data, spec);
    clip::set_image(img);

  } else if (!strcasecmp(argv[1], "grey")) {
    uint8_t data[] = {
      0x00, 0x3f, 0x7f, 0xbf,
      0x3f, 0x7f, 0xbf, 0xff
    };
    clip::image_spec spec;
    spec.width = 4;
    spec.height = 2;
    int bytesPerPixel = 1;
    spec.bits_per_pixel = bytesPerPixel << 3;
    spec.bytes_per_row = spec.width * bytesPerPixel;
    spec.grey_mask = 0xff;
    spec.grey_shift = 0;
    clip::image img(data, spec);
    clip::set_image(img);

  } else if (!strcasecmp(argv[1], "grey_alpha")) {
    uint8_t data[] = {
      0x00, 0xff, 0x3f, 0xff, 0x7f, 0xff, 0xbf, 0xff,
      0x3f, 0x7f, 0x7f, 0x7f, 0xbf, 0x7f, 0xff, 0x7f
    };
    clip::image_spec spec;
    spec.width = 4;
    spec.height = 2;
    int bytesPerPixel = 2;
    spec.bits_per_pixel = bytesPerPixel << 3;
    spec.bytes_per_row = spec.width * bytesPerPixel;
    spec.grey_mask = 0xff;
    spec.grey_shift = 0;
    spec.alpha_mask = 0xff00;
    spec.alpha_shift = 8;
    clip::image img(data, spec);
    clip::set_image(img);

  } else if (!strcasecmp(argv[1], "rgb")) {
    uint8_t data[] = {
      0x00, 0x00, 0xff,
      0x00, 0xff, 0x00,
      0xff, 0x00, 0x00,
      0x00, 0x00, 0xff,
      0x00, 0xff, 0x00,
      0xff, 0x00, 0x00,
    };
    clip::image_spec spec;
    spec.width = 3;
    spec.height = 2;
    int bytesPerPixel = 3;
    spec.bits_per_pixel = bytesPerPixel << 3;
    spec.bytes_per_row = spec.width * bytesPerPixel;
    spec.red_mask = 0xff;
    spec.green_mask = 0xff00;
    spec.blue_mask = 0xff0000;
    spec.red_shift = 0;
    spec.green_shift = 8;
    spec.blue_shift = 16;
    clip::image img(data, spec);
    clip::set_image(img);

  } else if (!strcasecmp(argv[1], "palette")) {
    uint8_t data[] = {
      0, 1, 2, 3,
      4, 5, 6, 7,
      8, 9, 10, 11
    };
    std::vector<std::array<uint8_t, 4>> palette = {
      {0xff, 0x00, 0x00, 0xff},
      {0x00, 0xff, 0x00, 0xff},
      {0x00, 0x00, 0xff, 0xff},
      {0xff, 0xff, 0x00, 0xff},
      {0x00, 0xff, 0xff, 0xff},
      {0xff, 0x00, 0xff, 0xff},
      {0x7f, 0x00, 0x00, 0xff},
      {0x00, 0x7f, 0x00, 0xff},
      {0x00, 0x00, 0x7f, 0xff},
      {0x7f, 0x7f, 0x00, 0xff},
      {0x00, 0x7f, 0x7f, 0xff},
      {0x7f, 0x00, 0x7f, 0xff},
    };
    clip::image_spec spec;
    spec.width = 4;
    spec.height = 3;
    int bytesPerPixel = 1;
    spec.bits_per_pixel = bytesPerPixel << 3;
    spec.bytes_per_row = spec.width * bytesPerPixel;
    spec.index_mask = 0xff;
    spec.index_shift = 0;
    clip::image img(data, spec, palette);
    clip::set_image(img);
  } else if (!strcasecmp(argv[1], "palette_alpha")) {
    uint8_t data[] = {
      0, 1, 2, 3,
      4, 5, 6, 7,
      8, 9, 10, 11
    };
    std::vector<std::array<uint8_t, 4>> palette = {
      {0xff, 0x00, 0x00, 0x7f},
      {0x00, 0xff, 0x00, 0xff},
      {0x00, 0x00, 0xff, 0x7f},
      {0xff, 0xff, 0x00, 0xff},
      {0x00, 0xff, 0xff, 0x7f},
      {0xff, 0x00, 0xff, 0xff},
      {0x7f, 0x00, 0x00, 0x7f},
      {0x00, 0x7f, 0x00, 0xff},
      {0x00, 0x00, 0x7f, 0x7f},
      {0x7f, 0x7f, 0x00, 0xff},
      {0x00, 0x7f, 0x7f, 0x7f},
      {0x7f, 0x00, 0x7f, 0xff},
    };
    clip::image_spec spec;
    spec.width = 4;
    spec.height = 3;
    int bytesPerPixel = 1;
    spec.bits_per_pixel = bytesPerPixel << 3;
    spec.bytes_per_row = spec.width * bytesPerPixel;
    spec.index_mask = 0xff;
    spec.index_shift = 0;
    clip::image img(data, spec, palette);
    clip::set_image(img);
  }
}
