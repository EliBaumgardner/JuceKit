module JuceKit.Core;

namespace JuceKit
{

bool replaceFile(const juce::File& file, const juce::MemoryBlock& bytes)
{
    const juce::TemporaryFile temporary(file);

    const juce::File scratchFile = temporary.getFile();

    const juce::int64 byteCount = static_cast<juce::int64>(bytes.getSize());

    std::unique_ptr<juce::FileOutputStream> stream = scratchFile.createOutputStream();

    if (stream == nullptr) {
        return false;
    }

    const bool written = bytes.isEmpty() || stream->write(bytes.getData(), bytes.getSize());

    stream->flush();

    const bool flushed = stream->getStatus().wasOk();

    stream.reset();

    if (! written || ! flushed || scratchFile.getSize() != byteCount) {
        return false;
    }

    return temporary.overwriteTargetFileWithTemporary();
}

}
