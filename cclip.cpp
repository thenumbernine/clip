#include "cclip.h"
#include "clip.h"
#include <string.h>	//memcpy

static_assert(std::is_same<clip::format, ClipFormat>::value, "clip::format doesn't match");

//these are different types even if they are identical ...
//static_assert(std::is_same<clip::error_handler, ClipErrorHandler>::value, "clip::error_handler doesn't match");

// can I 'forward declare' a struct in a C header, then 'using' it later in a C++ file?
// kind of like type prototyping ... would be useful instead of a bunch of static-casts ...
//sadly no ...

static_assert(sizeof(clip::image_spec) == sizeof(ClipImageSpec), "clip::image_spec and ClipImageSpec size doesn't match");
#define ASSERT_FIELDS_MATCH(FIELD)\
static_assert(sizeof(((clip::image_spec*)nullptr)->FIELD) == sizeof(((ClipImageSpec*)nullptr)->FIELD), "clip::image_spec and ClipImageSpec field " #FIELD " size doesn't match");\
static_assert(offsetof(clip::image_spec, FIELD) == offsetof(ClipImageSpec, FIELD), "clip::image_spec and ClipImageSpec field " #FIELD " offset doesn't match");
ASSERT_FIELDS_MATCH(width)
ASSERT_FIELDS_MATCH(height)
ASSERT_FIELDS_MATCH(bits_per_pixel)
ASSERT_FIELDS_MATCH(bytes_per_row)
ASSERT_FIELDS_MATCH(red_mask)
ASSERT_FIELDS_MATCH(green_mask)
ASSERT_FIELDS_MATCH(blue_mask)
ASSERT_FIELDS_MATCH(alpha_mask)
ASSERT_FIELDS_MATCH(red_shift)
ASSERT_FIELDS_MATCH(green_shift)
ASSERT_FIELDS_MATCH(blue_shift)
ASSERT_FIELDS_MATCH(alpha_shift)


CCLIP_API ClipLock * clip_lock_new() {
	return (ClipLock*)new clip::lock();
}

CCLIP_API ClipLock * clip_lock_new_p(void * native_window_handle) {
	return (ClipLock*)new clip::lock(native_window_handle);
}

CCLIP_API void clip_lock_free(ClipLock * lock) {
	delete (clip::lock*)lock;
}

CCLIP_API bool clip_lock_locked(ClipLock const * lock) {
	return ((clip::lock const *)lock)->locked();
}

CCLIP_API bool clip_lock_clear(ClipLock * lock) {
	return ((clip::lock *)lock)->clear();
}

CCLIP_API bool clip_lock_is_convertible(ClipLock const * lock, ClipFormat f) {
	return ((clip::lock const *)lock)->is_convertible(f);
}

CCLIP_API bool clip_lock_set_data(ClipLock * lock, ClipFormat f, char const * buf, size_t len) {
	return ((clip::lock *)lock)->set_data(f, buf, len);
}

CCLIP_API bool clip_lock_get_data(ClipLock const * lock, ClipFormat f, char * buf, size_t len) {
	return ((clip::lock const *)lock)->get_data(f, buf, len);
}

CCLIP_API size_t clip_lock_get_data_length(ClipLock const * lock, ClipFormat f) {
	return ((clip::lock const *)lock)->get_data_length(f);
}

#if CLIP_ENABLE_IMAGE
CCLIP_API bool clip_lock_set_image(ClipLock * lock, ClipImage const * image) {
	return ((clip::lock *)lock)->set_image(*(clip::image const *)image);
}

CCLIP_API bool clip_lock_get_image(ClipLock const * lock, ClipImage * image) {
	return ((clip::lock const *)lock)->get_image(*(clip::image *)image);
}

CCLIP_API bool clip_lock_get_image_spec(ClipLock const * lock, ClipImageSpec * spec) {
	return ((clip::lock const *)lock)->get_image_spec(*(clip::image_spec*)spec);
}

CCLIP_API bool clip_lock_get_image_palette_data(ClipLock const * lock, unsigned char * palette_data, size_t * size) {
	return ((clip::lock const *)lock)->get_image_palette_data(palette_data, size);
}

#endif
#if CLIP_ENABLE_LIST_FORMATS
#error TODO you are here, make a vector-getter for C
#endif

CCLIP_API ClipFormat clip_register_format(char const * name, size_t len) {
	return clip::register_format(std::string(name, len));
}

CCLIP_API ClipFormat clip_empty_format() {
	return clip::empty_format();
}

CCLIP_API ClipFormat clip_text_format() {
	return clip::text_format();
}

#if CLIP_ENABLE_IMAGE
CCLIP_API ClipFormat clip_image_format() {
	return clip::image_format();
}
#endif

CCLIP_API bool clip_has(ClipFormat f) {
	return clip::has(f);
}

CCLIP_API bool clip_clear() {
	return clip::clear();
}

CCLIP_API void clip_set_error_handler(ClipErrorHandler f) {
	clip::set_error_handler((clip::error_handler)f);
}

CCLIP_API ClipErrorHandler clip_get_error_handler() {
	return (ClipErrorHandler)clip::get_error_handler();
}

CCLIP_API bool clip_set_text(char const * value, size_t len) {
	return clip::set_text(std::string(value,len));
}

CCLIP_API bool clip_get_text(char * valuecptr, size_t * len) {
	std::string value;
	if (!clip::get_text(value)) return false;
	if (len) {
		// TODO +1 for null term?
		*len = value.size();
	}
	if (valuecptr) {
		memcpy(
			valuecptr,
			value.c_str(),
			// should I allow the user to specify a buffer size?
			// if so, then should I increment the 'len' upon reading above to include +1 for string length? (is this what glGetProgramInfoLog GL_INFO_LOG_LENGTH requires?)
			len ? std::max(*len, value.size()+1) :
			value.size()+1
		);
	}
	return true;
}

#if CLIP_ENABLE_IMAGE
CCLIP_API ClipImage * clip_image_new() {
	return (ClipImage*)new clip::image();
}

CCLIP_API ClipImage * clip_image_new_p(ClipImageSpec const * spec) {
	return (ClipImage*)new clip::image(*(clip::image_spec const *)spec);
}

CCLIP_API ClipImage * clip_image_new_pp(void const * data, ClipImageSpec const * spec) {
	return (ClipImage*)new clip::image(data, *(clip::image_spec const *)spec);
}

CCLIP_API ClipImage * clip_image_new_ppp(void const * data, ClipImageSpec const * spec_, unsigned char const * paletteData) {
	clip::image_spec const * spec = (clip::image_spec const *)spec_;
	std::vector<std::array<uint8_t, 4>> palette;
	for (int i = 0; i < spec->palette_length; ++i) {
		palette.push_back(std::array<uint8_t, 4>{
			paletteData[0 + (i << 2)],
			paletteData[1 + (i << 2)],
			paletteData[2 + (i << 2)],
			paletteData[3 + (i << 2)]
		});
	}
	return (ClipImage*)new clip::image(data, *spec, palette);
}

CCLIP_API ClipImage * clip_image_new_fromImage(ClipImage const * image) {
	// TODO will this trigger the ref ctor or the move ctor?
	// when it shouldn't be moved ...
	return (ClipImage*)new clip::image(*(clip::image const *)image);
}

CCLIP_API void clip_image_free(ClipImage * image) {
	delete (clip::image*)image;
}

CCLIP_API char * clip_image_data(ClipImage const * image) {
	return ((clip::image const *)image)->data();
}

CCLIP_API unsigned char const * clip_image_palette_data(ClipImage const * image, size_t * length) {
	auto const & palette = ((clip::image const *)image)->getPalette();
	if (length) *length = palette.size();
	auto const & palData = palette.data();
	return palData->data();
}

CCLIP_API ClipImageSpec const * clip_image_spec(ClipImage const * image) {
	return (ClipImageSpec const *)&((clip::image const *)image)->spec();
}

CCLIP_API bool clip_image_is_valid(ClipImage const * image) {
	return ((clip::image const *)image)->is_valid();
}

CCLIP_API void clip_image_reset(ClipImage * image) {
	((clip::image*)image)->reset();
}

CCLIP_API bool clip_set_image(ClipImage const * image) {
	return clip::set_image(*(clip::image const *)image);
}

CCLIP_API bool clip_get_image(ClipImage * image) {
	return clip::get_image(*(clip::image*)image);
}

CCLIP_API bool clip_get_image_spec(ClipImageSpec * spec) {
	return clip::get_image_spec(*(clip::image_spec*)spec);
}
#endif

CCLIP_API void clip_set_x11_wait_timeout(int msecs) {
	clip::set_x11_wait_timeout(msecs);
}

CCLIP_API int clip_get_x11_wait_timeout() {
	return clip::get_x11_wait_timeout();
}
