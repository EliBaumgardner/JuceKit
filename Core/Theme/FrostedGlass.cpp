module JuceKit.Core;

namespace KitUI
{

FrostedGlass::FrostedGlass(const Theme& theme)
    : theme(theme)
{
}

void FrostedGlass::draw(juce::Graphics& graphics, juce::Component& surface, juce::Component& backdrop, juce::Rectangle<int> area)
{
    const juce::Rectangle<int> backdropArea  = backdrop.getLocalBounds().expanded(reach);
    const juce::Rectangle<int> frostedBounds = (backdropArea.withZeroOrigin().toFloat() * imageScale).toNearestInt();

    const juce::Point<float> backdropOrigin = surface.getLocalPoint(&backdrop, backdropArea.getPosition()).toFloat();

    juce::Graphics::ScopedSaveState savedState(graphics);

    if (! graphics.clipRegionIntersects(area)) {
        return;
    }

    if (backdropImage.getBounds() != frostedBounds) {
        backdropImage = juce::Image(juce::Image::ARGB, frostedBounds.getWidth(), frostedBounds.getHeight(), true, juce::SoftwareImageType());
        backdropStale = true;
    }

    if (backdropStale) {
        rebuildBackdrop(backdrop, backdropArea);
    }

    graphics.reduceClipRegion(area);
    graphics.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    graphics.drawImageTransformed(backdropImage, juce::AffineTransform::scale(1.0f / imageScale).translated(backdropOrigin));

    graphics.setColour(theme.barColour);
    graphics.fillRect(area);
}

static void paintBackdropScene(juce::Component& backdrop, juce::Graphics& backdropGraphics)
{
    backdrop.paint(backdropGraphics);

    for (juce::Component* child : backdrop.getChildren()) {
        if (! child->isVisible() || ! backdropGraphics.clipRegionIntersects(child->getBoundsInParent())) {
            continue;
        }

        juce::Graphics::ScopedSaveState childState(backdropGraphics);

        backdropGraphics.addTransform(child->getTransform());
        backdropGraphics.setOrigin(child->getPosition());

        if (child->getAlpha() < 1.0f) {
            backdropGraphics.beginTransparencyLayer(child->getAlpha());
        }

        child->paint(backdropGraphics);

        if (child->getAlpha() < 1.0f) {
            backdropGraphics.endTransparencyLayer();
        }
    }
}

void FrostedGlass::rebuildBackdrop(juce::Component& backdrop, juce::Rectangle<int> backdropArea)
{
    const juce::Point<int> backdropPosition = backdropArea.getPosition();

    const juce::Rectangle<int> frostFreeArea = unfrostedArea.reduced(reach);

    const juce::AffineTransform frostScaling = juce::AffineTransform::scale(imageScale);

    juce::Graphics backdropGraphics(backdropImage);

    backdropImage.clear(backdropImage.getBounds());

    backdropGraphics.addTransform(frostScaling);
    backdropGraphics.setOrigin(-backdropPosition);
    backdropGraphics.excludeClipRegion(frostFreeArea);

    paintingBackdrop = true;

    paintBackdropScene(backdrop, backdropGraphics);

    paintingBackdrop = false;

    blur(backdropImage);

    repaintChanges(backdrop, backdropPosition);

    backdropStale = false;
}

void FrostedGlass::blur(juce::Image& frosted)
{
    const int                          centreTap    = kernelSize / 2;
    const double                       radiusFactor = -1.0 / (blurRadius * blurRadius * 2.0);
    juce::Image::BitmapData            pixels(frosted, juce::Image::BitmapData::readWrite);
    const int                          rowLength    = pixels.width * pixels.pixelStride;
    std::vector<float>                 rowPass(static_cast<size_t>(rowLength * pixels.height), 0.0f);
    std::vector<float>                 columnPass(static_cast<size_t>(rowLength), 0.0f);
    std::array<float, kernelSize> weights {};
    float                              weightSum    = 0.0f;

    for (int tap = 0; tap < kernelSize; ++tap) {
        const int offset = tap - centreTap;

        weights[static_cast<size_t>(tap)]  = static_cast<float>(std::exp(radiusFactor * offset * offset));
        weightSum                         += weights[static_cast<size_t>(tap)];
    }

    for (float& weight : weights) {
        weight /= weightSum;
    }

    for (int y = 0; y < pixels.height; ++y) {
        for (int tap = 0; tap < kernelSize; ++tap) {
            const int                shift   = tap - centreTap;
            const int                firstX  = std::max(0, -shift);
            const int                lastX   = std::min(pixels.width, pixels.width - shift);
            const float              weight  = weights[static_cast<size_t>(tap)];
            const juce::uint8* const source  = pixels.getLinePointer(y) + (firstX + shift) * pixels.pixelStride;
            float* const             blurred = rowPass.data() + y * rowLength + firstX * pixels.pixelStride;

            for (int index = 0; index < (lastX - firstX) * pixels.pixelStride; ++index) {
                blurred[index] += weight * source[index];
            }
        }
    }

    for (int y = 0; y < pixels.height; ++y) {
        juce::uint8* const target = pixels.getLinePointer(y);

        std::fill(columnPass.begin(), columnPass.end(), 0.0f);

        for (int tap = 0; tap < kernelSize; ++tap) {
            const int sourceY = y + tap - centreTap;

            if (sourceY < 0 || sourceY >= pixels.height) {
                continue;
            }

            const float        weight = weights[static_cast<size_t>(tap)];
            const float* const source = rowPass.data() + sourceY * rowLength;

            for (int index = 0; index < rowLength; ++index) {
                columnPass[static_cast<size_t>(index)] += weight * source[index];
            }
        }

        for (int index = 0; index < rowLength; ++index) {
            target[index] = static_cast<juce::uint8>(juce::jmin(0xff, juce::roundToInt(columnPass[static_cast<size_t>(index)])));
        }
    }
}

static std::vector<bool> copyChangedTiles(const juce::Image& frostedImage, juce::Image& shownImage, int tileColumns, int tileRows)
{
    if (shownImage.getBounds() != frostedImage.getBounds()) {
        shownImage = juce::Image(juce::Image::ARGB, frostedImage.getWidth(), frostedImage.getHeight(), true, juce::SoftwareImageType());
    }

    const juce::Image::BitmapData frosted(frostedImage, juce::Image::BitmapData::readOnly);

    juce::Image::BitmapData shown(shownImage, juce::Image::BitmapData::readWrite);

    const size_t pixelBytes = static_cast<size_t>(frosted.pixelStride);
    const size_t rowBytes   = static_cast<size_t>(frosted.width) * pixelBytes;
    const size_t tileCount  = static_cast<size_t>(tileColumns * tileRows);

    std::vector<bool> changedTiles(tileCount, false);

    for (int y = 0; y < frosted.height; ++y) {
        const juce::uint8* const source = frosted.getLinePointer(y);
        juce::uint8* const       target = shown.getLinePointer(y);

        for (int x = 0; x < frosted.width; ++x) {
            const size_t pixel = static_cast<size_t>(x) * pixelBytes;

            if (std::memcmp(source + pixel, target + pixel, pixelBytes) != 0) {
                changedTiles[static_cast<size_t>((y / FrostedGlass::tileSize) * tileColumns + x / FrostedGlass::tileSize)] = true;
            }
        }

        std::memcpy(target, source, rowBytes);
    }

    return changedTiles;
}

void FrostedGlass::repaintChanges(juce::Component& backdrop, juce::Point<int> backdropOrigin)
{
    const int tileColumns = (backdropImage.getWidth() + tileSize - 1) / tileSize;
    const int tileRows    = (backdropImage.getHeight() + tileSize - 1) / tileSize;

    const std::vector<bool> changedTiles = copyChangedTiles(backdropImage, shownBackdrop, tileColumns, tileRows);

    for (int row = 0; row < tileRows; ++row) {
        for (int column = 0; column < tileColumns; ++column) {
            int runEnd = column;

            while (runEnd < tileColumns && changedTiles[static_cast<size_t>(row * tileColumns + runEnd)]) {
                ++runEnd;
            }

            if (runEnd > column) {
                const juce::Rectangle<float> tiles(static_cast<float>(column * tileSize), static_cast<float>(row * tileSize),
                                                   static_cast<float>((runEnd - column) * tileSize), static_cast<float>(tileSize));

                const juce::Rectangle<int> changedArea = (tiles / imageScale).getSmallestIntegerContainer() + backdropOrigin;

                backdrop.repaint(changedArea);

                column = runEnd;
            }
        }
    }
}

}
