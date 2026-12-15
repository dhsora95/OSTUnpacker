#include "vgmb/AudioProber.hpp"
extern "C" {
    #include <libvgmstream.h>
    #include <libvgmstream_streamfile.h>
}
namespace vgmb {

std::optional<AudioInfo> ProbeAudio(const std::filesystem::path& filePath, int subsong){
    libstreamfile_t* streamFile = libstreamfile_open_from_stdio(filePath.string().c_str());
    if(!streamFile){
        return std::nullopt;
    }

    libvgmstream_t* vgm = libvgmstream_init();
    if(!vgm){
        libstreamfile_close(streamFile);
        return std::nullopt;
    }

    int err = libvgmstream_open_stream(vgm, streamFile, subsong);
    if (err < 0 || !vgm->format) {
        libvgmstream_free(vgm);
        libstreamfile_close(streamFile);
        return std::nullopt;
    }

    AudioInfo info;
    info.sampleRate = vgm->format->sample_rate;
    info.channels = vgm->format->channels;
    info.numSamples = vgm->format->stream_samples;
    info.hasLoop = (vgm->format->loop_flag != 0);
    info.loopStart = vgm->format->loop_start;
    info.loopEnd = vgm->format->loop_end;
    info.subsongCount = vgm->format->subsong_count;

    libvgmstream_free(vgm);
    libstreamfile_close(streamFile);

    return info;
}
}