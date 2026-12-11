#include "arbor/rendering/RenderTypes.h"

#include <cassert>

int main() {
    using arbor::rendering::DamageRect;
    using arbor::rendering::FrameMetadata;
    using arbor::rendering::PixelSize;
    using arbor::rendering::SurfaceRole;

    static_assert(static_cast<unsigned>(SurfaceRole::BrowserUi) !=
                  static_cast<unsigned>(SurfaceRole::WebContent));

    assert((PixelSize{1920, 1080}.IsValid()));
    assert((!PixelSize{0, 1080}.IsValid()));
    assert((!PixelSize{20000, 1080}.IsValid()));

    const PixelSize size{1920, 1080};
    assert((DamageRect{0, 0, 1920, 1080}.Fits(size)));
    assert((!DamageRect{-1, 0, 10, 10}.Fits(size)));
    assert((!DamageRect{1910, 0, 20, 10}.Fits(size)));
    assert((!DamageRect{0, 0, 0, 10}.Fits(size)));

    FrameMetadata frame;
    frame.sequence = 1;
    frame.size = size;
    frame.deviceScaleFactor = 1.25F;
    frame.hasAlpha = true;
    frame.damage.push_back({0, 0, 1920, 1080});
    assert(frame.IsValid());

    frame.sequence = 0;
    assert(!frame.IsValid());
    frame.sequence = 2;
    frame.deviceScaleFactor = 0.0F;
    assert(!frame.IsValid());
    frame.deviceScaleFactor = 1.0F;
    frame.damage.push_back({1919, 0, 2, 1});
    assert(!frame.IsValid());

    return 0;
}
