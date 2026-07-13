#pragma once
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <vector>

struct AudioFormat {
    int sampleRate;
    int bitDepth;
    int channels;
};

class SoundOutputFormat {
public:
    SoundOutputFormat();
    ~SoundOutputFormat();

    bool init_device();
    std::vector<AudioFormat> read_available_output_format();
    bool set_output_format(const AudioFormat& targetFormat);

private:
    IMMDevice* audioDevice;
    IAudioClient* audioClient;

    void release_resources();
};