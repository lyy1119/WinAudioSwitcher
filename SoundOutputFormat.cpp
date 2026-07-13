#include <initguid.h>
#include "SoundOutputFormat.h"
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>
#include <mmreg.h>
#include <ksmedia.h>

#ifndef KSDATAFORMAT_SUBTYPE_PCM
#define STATIC_KSDATAFORMAT_SUBTYPE_PCM \
    0x00000001G, 0x0000, 0x0010, 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71
DEFINE_GUIDSTRUCT("00000001-0000-0010-8000-00aa00389b71", KSDATAFORMAT_SUBTYPE_PCM);
#define KSDATAFORMAT_SUBTYPE_PCM DEFINE_GUIDNAMED(KSDATAFORMAT_SUBTYPE_PCM)
#endif

// #pragma comment(lib, "ole32.lib")
// #pragma comment(lib, "Propsys.lib")

SoundOutputFormat::SoundOutputFormat() : audioDevice(nullptr), audioClient(nullptr) {
    CoInitialize(nullptr);
}

SoundOutputFormat::~SoundOutputFormat() {
    release_resources();
    CoUninitialize();
}

void SoundOutputFormat::release_resources() {
    if (audioClient) {
        audioClient->Release();
        audioClient = nullptr;
    }
    if (audioDevice) {
        audioDevice->Release();
        audioDevice = nullptr;
    }
}

bool SoundOutputFormat::init_device() {
    release_resources();

    IMMDeviceEnumerator* deviceEnumerator = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, 
                                  __uuidof(IMMDeviceEnumerator), (void**)&deviceEnumerator);
    if (FAILED(hr)) return false;

    hr = deviceEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &audioDevice);
    deviceEnumerator->Release();

    if (FAILED(hr)) return false;

    hr = audioDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&audioClient);
    return SUCCEEDED(hr);
}

std::vector<AudioFormat> SoundOutputFormat::read_available_output_format() {
    std::vector<AudioFormat> availableFormats;
    if (!audioClient) return availableFormats;

    const int testSampleRates[] = { 44100, 48000, 88200, 96000, 192000 };
    const int testBitDepths[] = { 16, 24, 32 };

    WAVEFORMATEXTENSIBLE waveFormat = {};
    waveFormat.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    waveFormat.Format.nChannels = 2; // 默认测试双声道
    waveFormat.Format.cbSize = 22;
    waveFormat.SubFormat = KSDATAFORMAT_SUBTYPE_PCM;

    for (int sampleRate : testSampleRates) {
        for (int bitDepth : testBitDepths) {
            waveFormat.Format.nSamplesPerSec = sampleRate;
            waveFormat.Format.wBitsPerSample = bitDepth;
            waveFormat.Format.nBlockAlign = (waveFormat.Format.nChannels * waveFormat.Format.wBitsPerSample) / 8;
            waveFormat.Format.nAvgBytesPerSec = waveFormat.Format.nSamplesPerSec * waveFormat.Format.nBlockAlign;
            waveFormat.Samples.wValidBitsPerSample = bitDepth;

            WAVEFORMATEX* closestMatch = nullptr;
            HRESULT hr = audioClient->IsFormatSupported(AUDCLNT_SHAREMODE_SHARED, (WAVEFORMATEX*)&waveFormat, &closestMatch);

            if (hr == S_OK) {
                AudioFormat supportedFormat;
                supportedFormat.sampleRate = sampleRate;
                supportedFormat.bitDepth = bitDepth;
                supportedFormat.channels = 2;
                availableFormats.push_back(supportedFormat);
            }

            if (closestMatch) {
                CoTaskMemFree(closestMatch);
            }
        }
    }
    return availableFormats;
}

bool SoundOutputFormat::set_output_format(const AudioFormat& targetFormat) {
    if (!audioDevice) return false;

    IPropertyStore* propertyStore = nullptr;
    // 请求读写权限，此处若无管理员权限可能返回 E_ACCESSDENIED
    HRESULT hr = audioDevice->OpenPropertyStore(STGM_READWRITE, &propertyStore);
    if (FAILED(hr)) return false;

    WAVEFORMATEXTENSIBLE newFormat = {};
    newFormat.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    newFormat.Format.nChannels = targetFormat.channels;
    newFormat.Format.nSamplesPerSec = targetFormat.sampleRate;
    newFormat.Format.wBitsPerSample = targetFormat.bitDepth;
    newFormat.Format.nBlockAlign = (targetFormat.channels * targetFormat.bitDepth) / 8;
    newFormat.Format.nAvgBytesPerSec = targetFormat.sampleRate * newFormat.Format.nBlockAlign;
    newFormat.Format.cbSize = 22;
    newFormat.Samples.wValidBitsPerSample = targetFormat.bitDepth;
    newFormat.SubFormat = KSDATAFORMAT_SUBTYPE_PCM;

    PROPVARIANT propVar;
    PropVariantInit(&propVar);
    propVar.vt = VT_BLOB;
    propVar.blob.cbSize = sizeof(WAVEFORMATEXTENSIBLE);
    propVar.blob.pBlobData = (BYTE*)&newFormat;

    // 修改 PKEY_AudioEngine_DeviceFormat
    hr = propertyStore->SetValue(PKEY_AudioEngine_DeviceFormat, propVar);
    if (SUCCEEDED(hr)) {
        hr = propertyStore->Commit();
    }

    PropVariantClear(&propVar);
    propertyStore->Release();
    
    return SUCCEEDED(hr);
}