#include <opxy/extension.hpp>
#include "song_text.h"

// Where you are, on every screen: the scene and the bar. The SDK's `frame` event (patches/) gives both.
namespace opxy { namespace extensions { namespace song_position {
namespace {
void frame(const Frame& drawn) { song_text::draw(drawn); }
}
extern constexpr Hooks hooks = Hooks().with_frame(frame);
}}}
