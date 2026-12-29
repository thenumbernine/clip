// Clip Library
// Copyright (c) 2015-2016 David Capello

#include "clip.h"
#include <cstdint>
#include <iomanip>
#include <iostream>

template<typename T>
static void print_channel(const clip::image& img,
                          const clip::image_spec& spec,
                          const std::string& channel_name,
                          const int channel_mask,
                          const int channel_shift,
                          const int channel_fill_width,
                          const int pixel_size) {
  std::cout << channel_name << ":" << std::endl;
  for (unsigned long y = 0; y < spec.height; ++y) {
    const char* p = (img.data() + spec.bytes_per_row * y);
    std::cout << "  ";
    for (unsigned long x = 0; x < spec.width; ++x, p += pixel_size) {
      std::cout << std::right << std::hex << std::setw(channel_fill_width)
                << (((*((T*)p)) & channel_mask) >> channel_shift) << " ";
    }
    std::cout << std::endl;
  }
}

template<typename T>
static void print_channels(const clip::image& img,
                           const clip::image_spec& spec,
                           const int channel_fill_width,
                           int pixel_size = sizeof(T)) {
  if (spec.red_mask)
    print_channel<T>(img,
      spec,
      "Red",
      spec.red_mask,
      spec.red_shift,
      channel_fill_width,
      pixel_size);
  if (spec.green_mask)
    print_channel<T>(img,
      spec,
      "Green",
      spec.green_mask,
      spec.green_shift,
      channel_fill_width,
      pixel_size);
  if (spec.blue_mask)
    print_channel<T>(img,
      spec,
      "Blue",
      spec.blue_mask,
      spec.blue_shift,
      channel_fill_width,
      pixel_size);
  if (spec.alpha_mask)
    print_channel<T>(img,
      spec,
      "Alpha",
      spec.alpha_mask,
      spec.alpha_shift,
      channel_fill_width,
      pixel_size);
  if (spec.index_mask)
    print_channel<T>(img,
      spec,
      "Index",
      spec.index_mask,
      spec.index_shift,
      channel_fill_width,
      pixel_size);
  if (spec.grey_mask)
    print_channel<T>(img,
      spec,
      "Grey",
      spec.grey_mask,
      spec.grey_shift,
      channel_fill_width,
      pixel_size);

}

int main() {
  if (!clip::has(clip::image_format())) {
    std::cout << "Clipboard doesn't contain an image" << std::endl;
    return 1;
  }

  clip::image img;
  if (!clip::get_image(img)) {
    std::cout << "Error getting image from clipboard" << std::endl;
    return 1;
  }

  clip::image_spec spec = img.spec();

  std::cout << "Image in clipboard " << spec.width << "x" << spec.height << " ("
            << spec.bits_per_pixel << "bpp)" << std::endl
            << "Format:" << std::endl
            << std::hex
            << "  Red   mask: " << spec.red_mask << std::endl
            << "  Green mask: " << spec.green_mask << std::endl
            << "  Blue  mask: " << spec.blue_mask << std::endl
            << "  Alpha mask: " << spec.alpha_mask << std::endl
            << "  Index mask: " << spec.index_mask << std::endl
            << "  Grey  mask: " << spec.grey_mask << std::endl
            << std::dec
            << "  Red   shift: " << spec.red_shift << std::endl
            << "  Green shift: " << spec.green_shift << std::endl
            << "  Blue  shift: " << spec.blue_shift << std::endl
            << "  Alpha shift: " << spec.alpha_shift << std::endl
            << "  Index shift: " << spec.index_shift << std::endl
            << "  Grey  shift: " << spec.grey_shift << std::endl
            << " palette length: " << spec.palette_length << std::endl
            << std::endl
            ;

  std::cout << "Bytes:" << std::endl;
  for (unsigned long y = 0; y < spec.height; ++y) {
    unsigned char* p = (unsigned char *)img.data() + (spec.bytes_per_row * y);
    std::cout << "  ";
    for (unsigned long x = 0; x < spec.width; ++x) {
      for (unsigned long byte = 0; byte < spec.bits_per_pixel >> 3; ++byte, ++p)
        std::cout << std::right << std::hex << std::setfill('0') << std::setw(2) << (int)*p
                  << " ";
    }
    std::cout << std::endl;
  }

  if (spec.palette_length) {
	assert(spec.palette_length == img.getPalette().size());
	std::cout << "Palette:" << std::endl;
    for (size_t i = 0; i < spec.palette_length; ++i) {
      unsigned char * p = (unsigned char *)img.getPalette().data() + (i << 2);
      std::cout << "  ";
      for (size_t j = 0; j < 4; ++j, ++p) {
        std::cout << std::hex << std::setfill('0') << std::setw(2) << (int)*p << " ";
      }
      std::cout << std::endl;
    }
  }

  switch (spec.bits_per_pixel) {
    case 16: print_channels<uint16_t>(img, spec, 2); break;
    case 24: print_channels<uint32_t>(img, spec, 2, 3); break;
    case 32: print_channels<uint32_t>(img, spec, 2); break;
    case 64: print_channels<uint64_t>(img, spec, 4); break;
  }
}
