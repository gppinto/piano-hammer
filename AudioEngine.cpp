#include "AudioEngine.h"
#include <sndfile.h>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <QDebug>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavutil/opt.h>
#include <libavutil/samplefmt.h>
#include <libavutil/channel_layout.h>
}

AudioEngine::AudioEngine(QObject *parent)
    : QObject(parent)
    , stream(nullptr)
    , sampleRate(44100)
    , channels(2)
    , currentPosition(0)
    , loopEnabled(false)
    , isProcessed(false)
    , pitchDetector(nullptr)
{
    Pa_Initialize();
    
    // Initialize aubio pitch detector
    pitchInput = new_fvec(2048);
    pitchOutput = new_fvec(1);
    pitchDetector = new_aubio_pitch("default", 2048, 512, sampleRate);
    aubio_pitch_set_unit(pitchDetector, "Hz");
}

AudioEngine::~AudioEngine()
{
    stop();
    Pa_Terminate();
    
    if (pitchDetector) {
        del_aubio_pitch(pitchDetector);
        del_fvec(pitchInput);
        del_fvec(pitchOutput);
    }
}

bool AudioEngine::loadFile(const QString &filePath)
{
    // Try libsndfile first (WAV, FLAC, OGG)
    SF_INFO sfInfo;
    memset(&sfInfo, 0, sizeof(sfInfo));
    SNDFILE *file = sf_open(filePath.toUtf8().constData(), SFM_READ, &sfInfo);
    
    if (file) {
        qDebug() << "Loading with libsndfile:" << filePath;
        
        sampleRate = sfInfo.samplerate;
        channels = sfInfo.channels;
        
        int numSamples = sfInfo.frames * sfInfo.channels;
        originalData.resize(numSamples);
        
        sf_readf_float(file, originalData.data(), sfInfo.frames);
        sf_close(file);
        
        processedData = originalData;
        isProcessed = false;
        currentPosition = 0;
        
        qDebug() << "Loaded successfully!";
        qDebug() << "Sample rate:" << sampleRate << "Channels:" << channels;
        qDebug() << "Samples:" << numSamples;
        
        return true;
    }
    
    // Fallback to FFmpeg (MP3, M4A, etc.)
    qDebug() << "libsndfile failed, trying FFmpeg for:" << filePath;
    
    AVFormatContext *formatContext = nullptr;
    if (avformat_open_input(&formatContext, filePath.toUtf8().constData(), nullptr, nullptr) != 0) {
        qDebug() << "FFmpeg: Failed to open file";
        return false;
    }
    
    if (avformat_find_stream_info(formatContext, nullptr) < 0) {
        qDebug() << "FFmpeg: Failed to find stream info";
        avformat_close_input(&formatContext);
        return false;
    }
    
    // Find audio stream
    int audioStreamIndex = -1;
    AVCodecParameters *codecParams = nullptr;
    for (unsigned int i = 0; i < formatContext->nb_streams; i++) {
        if (formatContext->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
            audioStreamIndex = i;
            codecParams = formatContext->streams[i]->codecpar;
            break;
        }
    }
    
    if (audioStreamIndex == -1) {
        qDebug() << "FFmpeg: No audio stream found";
        avformat_close_input(&formatContext);
        return false;
    }
    
    // Find decoder
    const AVCodec *codec = avcodec_find_decoder(codecParams->codec_id);
    if (!codec) {
        qDebug() << "FFmpeg: Codec not found";
        avformat_close_input(&formatContext);
        return false;
    }
    
    AVCodecContext *codecContext = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecContext, codecParams);
    
    if (avcodec_open2(codecContext, codec, nullptr) < 0) {
        qDebug() << "FFmpeg: Could not open codec";
        avcodec_free_context(&codecContext);
        avformat_close_input(&formatContext);
        return false;
    }
    
    sampleRate = codecContext->sample_rate;
    channels = codecContext->channels;
    
    // Setup resampler for float conversion
    SwrContext *swrContext = swr_alloc();
    
    // Get input channel layout
    uint64_t inChannelLayout = codecContext->channel_layout;
    if (inChannelLayout == 0) {
        inChannelLayout = av_get_default_channel_layout(channels);
    }
    
    uint64_t outChannelLayout = AV_CH_LAYOUT_STEREO;
    if (channels == 1) {
        outChannelLayout = AV_CH_LAYOUT_MONO;
    }
    
    av_opt_set_channel_layout(swrContext, "in_channel_layout", inChannelLayout, 0);
    av_opt_set_int(swrContext, "in_sample_rate", sampleRate, 0);
    av_opt_set_sample_fmt(swrContext, "in_sample_fmt", codecContext->sample_fmt, 0);
    av_opt_set_channel_layout(swrContext, "out_channel_layout", outChannelLayout, 0);
    av_opt_set_int(swrContext, "out_sample_rate", sampleRate, 0);
    av_opt_set_sample_fmt(swrContext, "out_sample_fmt", AV_SAMPLE_FMT_FLT, 0);
    
    swr_init(swrContext);
    
    // Read and decode
    originalData.clear();
    AVPacket *packet = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    
    while (av_read_frame(formatContext, packet) >= 0) {
        if (packet->stream_index == audioStreamIndex) {
            if (avcodec_send_packet(codecContext, packet) == 0) {
                while (avcodec_receive_frame(codecContext, frame) == 0) {
                    // Allocate output buffer
                    int maxOutputSamples = av_rescale_rnd(frame->nb_samples, sampleRate, sampleRate, AV_ROUND_UP);
                    uint8_t **outputBuffer = nullptr;
                    int outLinesize;
                    
                    av_samples_alloc_array_and_samples(&outputBuffer, &outLinesize, channels,
                                                       maxOutputSamples, AV_SAMPLE_FMT_FLT, 0);
                    
                    // Convert to float
                    int outputSamples = swr_convert(swrContext, outputBuffer, maxOutputSamples,
                                                    (const uint8_t **)frame->data, frame->nb_samples);
                    
                    if (outputSamples > 0) {
                        float *floatBuffer = (float *)outputBuffer[0];
                        for (int i = 0; i < outputSamples * channels; i++) {
                            originalData.push_back(floatBuffer[i]);
                        }
                    }
                    
                    if (outputBuffer) {
                        av_freep(&outputBuffer[0]);
                        av_freep(&outputBuffer);
                    }
                }
            }
        }
        av_packet_unref(packet);
    }
    
    // Cleanup
    av_frame_free(&frame);
    av_packet_free(&packet);
    swr_free(&swrContext);
    avcodec_free_context(&codecContext);
    avformat_close_input(&formatContext);
    
    processedData = originalData;
    isProcessed = false;
    currentPosition = 0;
    
    qDebug() << "FFmpeg load successful!";
    qDebug() << "Sample rate:" << sampleRate << "Channels:" << channels;
    qDebug() << "Samples:" << originalData.size();
    
    return !originalData.empty();
}

bool AudioEngine::play()
{
    if (processedData.empty())
        return false;
    
    stop();
    
    currentPosition = 0;
    
    PaError err = Pa_OpenDefaultStream(
        &stream,
        0,
        channels,
        paFloat32,
        sampleRate,
        256,
        audioCallback,
        this
    );
    
    if (err != paNoError) {
        qDebug() << "PortAudio error:" << Pa_GetErrorText(err);
        return false;
    }
    
    err = Pa_StartStream(stream);
    if (err != paNoError) {
        qDebug() << "PortAudio start error:" << Pa_GetErrorText(err);
        return false;
    }
    
    return true;
}

void AudioEngine::stop()
{
    if (stream) {
        Pa_StopStream(stream);
        Pa_CloseStream(stream);
        stream = nullptr;
    }
}

bool AudioEngine::reset()
{
    processedData = originalData;
    isProcessed = false;
    return true;
}

int AudioEngine::audioCallback(
    const void *inputBuffer,
    void *outputBuffer,
    unsigned long framesPerBuffer,
    const PaStreamCallbackTimeInfo *timeInfo,
    PaStreamCallbackFlags statusFlags,
    void *userData)
{
    AudioEngine *engine = static_cast<AudioEngine*>(userData);
    float *out = static_cast<float*>(outputBuffer);
    
    for (unsigned long i = 0; i < framesPerBuffer; ++i) {
        for (int ch = 0; ch < engine->channels; ++ch) {
            if (engine->currentPosition < engine->processedData.size()) {
                *out++ = engine->processedData[engine->currentPosition++];
            } else {
                if (engine->loopEnabled) {
                    engine->currentPosition = 0;
                    if (engine->currentPosition < engine->processedData.size()) {
                        *out++ = engine->processedData[engine->currentPosition++];
                    } else {
                        *out++ = 0.0f;
                    }
                } else {
                    *out++ = 0.0f;
                }
            }
        }
    }
    
    return engine->loopEnabled || engine->currentPosition < engine->processedData.size() 
           ? paContinue : paComplete;
}

bool AudioEngine::applyPianoHammer(float velocity, float hardness)
{
    if (originalData.empty())
        return false;
    
    processedData = originalData;
    
    int framesPerChannel = processedData.size() / channels;
    std::vector<float> envelope = generatePianoEnvelope(framesPerChannel, velocity, hardness);
    
    // Apply envelope
    for (int i = 0; i < framesPerChannel; ++i) {
        float env = (i < envelope.size()) ? envelope[i] : 0.0f;
        for (int ch = 0; ch < channels; ++ch) {
            int idx = i * channels + ch;
            if (idx < processedData.size()) {
                processedData[idx] *= env;
            }
        }
    }
    
    // Enhance harmonics for harder strikes
    if (velocity > 0.5f) {
        enhanceHarmonics(processedData.data(), processedData.size(), velocity);
    }
    
    normalizeAudio(processedData.data(), processedData.size());
    isProcessed = true;
    
    return true;
}

std::vector<float> AudioEngine::generatePianoEnvelope(int numSamples, float velocity, float hardness)
{
    std::vector<float> envelope(numSamples);
    
    // Attack time: 0.5ms to 10ms based on velocity
    float attackTimeMs = (1.0f - velocity * 0.7f) * 10.0f;
    attackTimeMs = std::max(attackTimeMs, 0.5f);
    int attackSamples = static_cast<int>(attackTimeMs * sampleRate / 1000.0f);
    
    // Decay rate: 2.0 to 5.0 based on velocity
    float decayRate = 2.0f + velocity * 3.0f;
    
    // Sustain level: higher for softer hits
    float sustainLevel = 0.1f + (1.0f - velocity) * 0.2f;
    
    // Attack curve: 1.5 to 3.0 based on hardness
    float attackCurve = 1.5f + hardness * 1.5f;
    
    // Overall amplitude
    float amplitudeScale = 0.3f + velocity * 0.7f;
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float amp = 0.0f;
        
        if (i < attackSamples) {
            // Attack phase
            float attackPhase = static_cast<float>(i) / attackSamples;
            amp = std::pow(attackPhase, 1.0f / attackCurve);
        } else {
            // Decay phase
            float decayPhase = (i - attackSamples) / static_cast<float>(sampleRate);
            amp = std::exp(-decayRate * decayPhase);
            
            // Sustain component
            float sustainComponent = sustainLevel * std::exp(-0.5f * decayPhase);
            amp = std::max(amp, sustainComponent);
        }
        
        envelope[i] = amp * amplitudeScale;
    }
    
    return envelope;
}

void AudioEngine::enhanceHarmonics(float *buffer, int numSamples, float velocity)
{
    float enhancementAmount = (velocity - 0.5f) * 0.4f;
    
    for (int i = 0; i < numSamples; ++i) {
        float sample = buffer[i];
        float enhanced = sample + enhancementAmount * std::tanh(sample * 3.0f);
        buffer[i] = std::clamp(enhanced, -1.0f, 1.0f);
    }
}

void AudioEngine::normalizeAudio(float *buffer, int numSamples)
{
    float maxVal = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        maxVal = std::max(maxVal, std::abs(buffer[i]));
    }
    
    if (maxVal > 0.99f) {
        float scale = 0.99f / maxVal;
        for (int i = 0; i < numSamples; ++i) {
            buffer[i] *= scale;
        }
    }
}

bool AudioEngine::exportWAV(const QString &filePath)
{
    if (processedData.empty())
        return false;
    
    SF_INFO sfInfo;
    sfInfo.samplerate = sampleRate;
    sfInfo.channels = channels;
    sfInfo.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;
    
    SNDFILE *file = sf_open(filePath.toUtf8().constData(), SFM_WRITE, &sfInfo);
    if (!file) {
        qDebug() << "Failed to create file:" << sf_strerror(nullptr);
        return false;
    }
    
    sf_writef_float(file, processedData.data(), processedData.size() / channels);
    sf_close(file);
    
    return true;
}

std::vector<float> AudioEngine::getWaveformData() const
{
    return processedData;
}

double AudioEngine::getDominantFrequency()
{
    if (processedData.empty() || currentPosition >= processedData.size())
        return 0.0;
    
    // Get window of samples around current position
    int windowSize = 2048;
    int startPos = std::max(0, currentPosition - windowSize);
    
    // Extract mono signal
    for (int i = 0; i < std::min(windowSize, (int)processedData.size() - startPos); ++i) {
        float sum = 0.0f;
        for (int ch = 0; ch < channels; ++ch) {
            int idx = startPos + i * channels + ch;
            if (idx < processedData.size()) {
                sum += processedData[idx];
            }
        }
        pitchInput->data[i] = sum / channels;
    }
    
    // Detect pitch
    aubio_pitch_do(pitchDetector, pitchInput, pitchOutput);
    float frequency = pitchOutput->data[0];
    
    return frequency;
}

std::vector<double> AudioEngine::getSpectrum()
{
    if (processedData.empty())
        return std::vector<double>();
    
    // Use current position for real-time spectrum
    int fftSize = 2048;
    int startPos = std::max(0, currentPosition - fftSize);
    
    std::vector<float> window(fftSize);
    for (int i = 0; i < fftSize && (startPos + i * channels) < processedData.size(); ++i) {
        float sum = 0.0f;
        for (int ch = 0; ch < channels; ++ch) {
            int idx = startPos + i * channels + ch;
            if (idx < processedData.size()) {
                sum += processedData[idx];
            }
        }
        window[i] = sum / channels;
    }
    
    performFFT(window);
    
    return magnitudeSpectrum;
}

void AudioEngine::performFFT(const std::vector<float> &input)
{
    int n = input.size();
    fftData.resize(n);
    magnitudeSpectrum.resize(n / 2);
    
    // Simple DFT (for production, use FFTW or similar)
    for (int k = 0; k < n / 2; ++k) {
        std::complex<double> sum(0.0, 0.0);
        for (int t = 0; t < n; ++t) {
            double hann = 0.5 * (1.0 - std::cos(2.0 * M_PI * t / (n - 1)));
            double angle = -2.0 * M_PI * k * t / n;
            sum += input[t] * hann * std::complex<double>(std::cos(angle), std::sin(angle));
        }
        fftData[k] = sum;
        magnitudeSpectrum[k] = std::abs(sum);
    }
}
