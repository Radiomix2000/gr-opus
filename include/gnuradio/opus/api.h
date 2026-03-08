#pragma once

#include <gnuradio/attributes.h>

#ifdef gnuradio_opus_EXPORTS
#define OPUS_API __GR_ATTR_EXPORT
#else
#define OPUS_API __GR_ATTR_IMPORT
#endif
