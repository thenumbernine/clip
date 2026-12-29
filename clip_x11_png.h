// Clip Library
// Copyright (c) 2018-2021 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#include "clip.h"

#include <algorithm>
#include <vector>

#include "png.h"

namespace clip { namespace x11 {

//////////////////////////////////////////////////////////////////////
// Functions to convert clip::image into png data to store it in the
// clipboard.

void write_data_fn(png_structp png, png_bytep buf, png_size_t len) {
  std::vector<uint8_t>& output = *(std::vector<uint8_t>*)png_get_io_ptr(png);
  const size_t i = output.size();
  output.resize(i + len);
  std::copy(buf, buf + len, output.begin() + i);
}

bool write_png(const image& image, std::vector<uint8_t>& output) {
  png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
  if (!png)
    return false;

  png_infop info = png_create_info_struct(png);
  if (!info) {
    png_destroy_write_struct(&png, nullptr);
    return false;
  }

  if (setjmp(png_jmpbuf(png))) {
    png_destroy_write_struct(&png, &info);
    return false;
  }

  png_set_write_fn(png, (png_voidp)&output, write_data_fn,
                   nullptr); // No need for a flush function

  const image_spec& spec = image.spec();
  int color_type;
  if (!spec.red_mask && !spec.green_mask && !spec.blue_mask && !spec.alpha_mask && !spec.index_mask && spec.grey_mask) {
    color_type = PNG_COLOR_TYPE_GRAY;
  } else if (!spec.red_mask && !spec.green_mask && !spec.blue_mask && !spec.alpha_mask && spec.index_mask && !spec.grey_mask) {
    color_type = PNG_COLOR_TYPE_PALETTE;
  } else if (spec.red_mask && spec.green_mask && spec.blue_mask && !spec.alpha_mask && !spec.index_mask && !spec.grey_mask) {
    color_type = PNG_COLOR_TYPE_RGB;
  } else if (spec.red_mask && spec.green_mask && spec.blue_mask && spec.alpha_mask && !spec.index_mask && !spec.grey_mask) {
    color_type = PNG_COLOR_TYPE_RGB_ALPHA;
  } else if (!spec.red_mask && !spec.green_mask && !spec.blue_mask && spec.alpha_mask && !spec.index_mask && spec.grey_mask) {
    color_type = PNG_COLOR_TYPE_GRAY_ALPHA;
  } else {
    return false; // errors would be nice
  }

  png_set_IHDR(png,
               info,
               spec.width,
               spec.height,
               8,   // always 8bpp
               color_type,
               PNG_INTERLACE_NONE,
               PNG_COMPRESSION_TYPE_BASE,
               PNG_FILTER_TYPE_BASE);

  if (spec.palette_length) {
    assert(spec.palette_length == image.getPalette().size());
    bool hasAlpha = false;
    png_color * pngpal = new png_color[spec.palette_length];
    for (int i = 0; i < spec.palette_length; ++i) {
      pngpal[i].red = image.getPalette()[i][0];
      pngpal[i].green = image.getPalette()[i][1];
      pngpal[i].blue = image.getPalette()[i][2];
      if (image.getPalette()[i][3] != 255) {
        hasAlpha = true;
      }
    }
    png_set_PLTE(png, info, pngpal, spec.palette_length);
    if (hasAlpha) {
      png_byte * transparencyAlpha = new png_byte[spec.palette_length];
      for (int i = 0; i < spec.palette_length; ++i) {
        transparencyAlpha[i] = image.getPalette()[i][3];
      }
      png_color_16 transparencyColor = {};
      png_set_tRNS(png, info, transparencyAlpha, spec.palette_length, &transparencyColor);
      delete[] transparencyAlpha;
    }
    delete[] pngpal;
  }

  png_write_info(png, info);
  png_set_packing(png);

  int const rowbytes = png_get_rowbytes(png, info);
  png_bytep row = (png_bytep)png_malloc(png, rowbytes);

  for (png_uint_32 y = 0; y < spec.height; ++y) {
    uint8_t const * src = (const uint8_t*)image.data() + (y * spec.bytes_per_row);
    uint8_t* dst = row;
    memcpy(dst, src, rowbytes);
    png_write_rows(png, &row, 1);
  }

  png_free(png, row);
  png_write_end(png, info);
  png_destroy_write_struct(&png, &info);
  return true;
}

//////////////////////////////////////////////////////////////////////
// Functions to convert png data stored in the clipboard to a
// clip::image.

struct read_png_io {
  const uint8_t* buf;
  size_t len;
  size_t pos;
};

void read_data_fn(png_structp png, png_bytep buf, png_size_t len) {
  read_png_io& io = *(read_png_io*)png_get_io_ptr(png);
  if (io.pos < io.len) {
    size_t n = std::min(len, io.len - io.pos);
    if (n > 0) {
      std::copy(io.buf + io.pos, io.buf + io.pos + n, buf);
      io.pos += n;
    }
  }
}

bool read_png(const uint8_t* buf, const size_t len, image* output_image, image_spec* output_spec) {
  png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
  if (!png)
    return false;

  png_infop info = png_create_info_struct(png);
  if (!info) {
    png_destroy_read_struct(&png, nullptr, nullptr);
    return false;
  }

  if (setjmp(png_jmpbuf(png))) {
    png_destroy_read_struct(&png, &info, nullptr);
    return false;
  }

  read_png_io io = { buf, len, 0 };
  png_set_read_fn(png, (png_voidp)&io, read_data_fn);

  png_read_info(png, info);

  png_uint_32 width, height;
  int bit_depth, color_type, interlace_type;
  png_get_IHDR(png,
               info,
               &width,
               &height,
               &bit_depth,
               &color_type,
               &interlace_type,
               nullptr,
               nullptr);

  image_spec spec;
  spec.width = width;
  spec.height = height;
  // spec.bytes_per_row = bit_depth * width;    // png_get_rowbytes(png, info)
  int const src_bytes_per_row = png_get_rowbytes(png, info);
  // round up to 4 bytes because windows bitmap I guess.
  spec.bytes_per_row = (src_bytes_per_row + 3) & ~3u;

  if (color_type == PNG_COLOR_TYPE_GRAY) {
    spec.bits_per_pixel = bit_depth;
    spec.grey_mask = 0xff;
    spec.grey_shift = 0;
  } else if (color_type == PNG_COLOR_TYPE_PALETTE) {
    spec.bits_per_pixel = bit_depth;
    spec.index_mask = 0xff;
    spec.index_shift = 0;
  } else if (color_type == PNG_COLOR_TYPE_RGB) {
    spec.bits_per_pixel = 3 * bit_depth;
    spec.red_mask = 0x000000ff;
    spec.red_shift = 0;
    spec.green_mask = 0x0000ff00;
    spec.green_shift = 8;
    spec.blue_mask = 0x00ff0000;
    spec.blue_shift = 16;
  } else if (color_type == PNG_COLOR_TYPE_RGB_ALPHA) {
    spec.bits_per_pixel = 4 * bit_depth;
    spec.red_mask = 0x000000ff;
    spec.red_shift = 0;
    spec.green_mask = 0x0000ff00;
    spec.green_shift = 8;
    spec.blue_mask = 0x00ff0000;
    spec.blue_shift = 16;
    spec.alpha_mask = 0xff000000;
    spec.alpha_shift = 24;
  } else if (color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
    spec.bits_per_pixel = 2 * bit_depth;
    spec.grey_mask = 0xff;
    spec.grey_shift = 0;
    spec.alpha_mask = 0xff00;
    spec.alpha_shift = 8;
  } else {
    return false;
  }

  if (output_image && width > 0 && height > 0) {
    png_set_strip_16(png); // Down to 8-bit (TODO we might support 16-bit values)
    png_set_packing(png);  // Use one byte if color depth < 8-bit

	if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
	  png_set_expand_gray_1_2_4_to_8(png);
	}

    std::vector<std::array<uint8_t, 4>> palette;
    if (color_type == PNG_COLOR_TYPE_PALETTE) {
      png_colorp pal;
      int numPal = 0;
      if (!png_get_PLTE(png, info, &pal, &numPal)) {
        return false;
      }
      png_bytep transparencyAlpha = {};
      int numTransparency = 0;
      png_color_16p transparencyColor;
      if (!png_get_tRNS(png, info, &transparencyAlpha, &numTransparency, &transparencyColor)) {
        numTransparency = 0;
      }
      for (int i = 0; i < numPal; ++i) {
        palette.push_back(std::array<uint8_t, 4>{
          pal[i].red,
          pal[i].green,
          pal[i].blue,
          (i < numTransparency) ? (uint8_t)transparencyAlpha[i] : (uint8_t)255
        });
	  }
    } else {
      png_set_tRNS_to_alpha(png);
    }

    spec.palette_length = palette.size();
    image img(spec, palette);

    int number_passes = png_set_interlace_handling(png);
    png_read_update_info(png, info);

    png_bytepp rows = (png_bytepp)png_malloc(png, sizeof(png_bytep) * height);
    for (png_uint_32 y = 0; y < height; ++y) {
      rows[y] = (png_bytep)png_malloc(png, src_bytes_per_row);
	}

    for (int pass = 0; pass < number_passes; ++pass) {
      for (png_uint_32 y = 0; y < height; ++y) {
        png_read_rows(png, rows + y, nullptr, 1);
	  }
	}

    for (png_uint_32 y = 0; y < height; ++y) {
      const uint8_t* src = rows[y];
      uint8_t * dst = (uint8_t *)img.data() + (y * spec.bytes_per_row);
	  memcpy(dst, src, spec.bytes_per_row);
      png_free(png, rows[y]);
    }
    png_free(png, rows);

    std::swap(*output_image, img);
  }

  png_destroy_read_struct(&png, &info, nullptr);

  if (output_spec)
    *output_spec = spec;

  return true;
}

}} // namespace clip::x11
