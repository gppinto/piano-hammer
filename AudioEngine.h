#ifndef AUDIOENGINE_H
#define AUDIOENGINE_H

#include <QObject>
#include <QString>
#include <vector>
#include <complex>
#include <portaudio.h>
#include <aubio/aubio.h>

class AudioEngine : public QObject
{
    Q_OBJECT

public:
    explicit AudioEngine(QObject *parent = nullptr);
    ~AudioEngine();
    
    bool loadFile(const QString &filePath);
    bool play();
    void stop();
    bool reset();
    
    bool applyPianoHammer(float velocity, float hardness);
    bool exportWAV(const QString &filePath);
    
    std::vector<float> getWaveformData() const;
    double getDominantFrequency();
    std::vector<double> getSpectrum();
    int getSampleRate() const { return sampleRate; }
    
    void setLoop(bool loop) { loopEnabled = loop; }

private:
    static int audioCallback(
        const void *inputBuffer,
        void *outputBuffer,
        unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo *timeInfo,
        PaStreamCallbackFlags statusFlags,
        void *userData
    );
    
    std::vector<float> generatePianoEnvelope(int numSamples, float velocity, float hardness);
    void enhanceHarmonics(float *buffer, int numSamples, float velocity);
    void normalizeAudio(float *buffer, int numSamples);
    void performFFT(const std::vector<float> &input);
    
    std::vector<float> originalData;
    std::vector<float> processedData;
    
    PaStream *stream;
    int sampleRate;
    int channels;
    int currentPosition;
    bool loopEnabled;
    bool isProcessed;
    
    // Aubio for pitch detection
    aubio_pitch_t *pitchDetector;
    fvec_t *pitchInput;
    fvec_t *pitchOutput;
    
    // FFT data
    std::vector<std::complex<double>> fftData;
    std::vector<double> magnitudeSpectrum;
};

#endif // AUDIOENGINE_H
