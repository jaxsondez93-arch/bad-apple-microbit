#include "pxt.h"
#include "ba_decoder.h"

using namespace pxt;

namespace baDecoder {

static ba::Decoder decoder;
static int frameWidth, frameHeight;

//%
void reset(Buffer video, int width, int height) {
    frameWidth = width;
    frameHeight = height;
    decoder.reset(video->data);
}

//%
void decode(Buffer video, Buffer frame, Buffer previous) {
    decoder.decode(video->data, frame->data, previous->data, frameWidth, frameHeight);
}

} // namespace baDecoder
