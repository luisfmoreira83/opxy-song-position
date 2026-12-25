#include <opxy/extension.hpp>
#include "song_text.h"

// Where you are, on every screen: the scene and the bar. The SDK's `frame` event (patches/) gives both.
namespace opxy { namespace extensions { namespace song_position {
namespace {
song_text::Bar bar;
void frame(const Frame& drawn) { bar.draw(drawn); }
}
extern constexpr Hooks hooks = Hooks().with_frame(frame);
}}}
