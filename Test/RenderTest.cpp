// Offline-test: syntetiserar ett tremolo-plockat moll-riff (Karplus-Strong),
// kör det genom Död och skriver WAV-filer + en skärmbild av GUI:t.
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioBuffer<float> makeRiff (double fs, bool bass, float seconds)
{
    const int n = (int) (fs * seconds);
    juce::AudioBuffer<float> buf (1, n);
    buf.clear();
    juce::Random rnd (13);
    // A-moll-ish black metal-progression (grundton + kvint), 16-delar i 180 bpm
    const float roots[] = { 110.0f, 87.31f, 98.0f, 82.41f };
    const int stepLen = (int) (fs * 60.0 / 180.0 / 4.0);
    std::vector<float> line; size_t idx = 0;
    int pos = 0, step = 0;
    while (pos < n)
    {
        float f = roots[(step / 32) % 4] * (bass ? 0.5f : 1.0f);
        const int period = juce::jmax (2, (int) (fs / f));
        line.assign ((size_t) period, 0.0f);
        for (auto& s : line) s = (rnd.nextFloat() * 2.0f - 1.0f) * 0.25f;
        idx = 0;
        for (int i = 0; i < stepLen && pos < n; ++i, ++pos)
        {
            const size_t j = (idx + 1) % line.size();
            const float out = line[idx];
            line[idx] = 0.996f * 0.5f * (line[idx] + line[j]);
            idx = j;
            // femte (kvint) på gitarr för powerchord-känsla
            buf.setSample (0, pos, out);
        }
        ++step;
    }
    // lägg på kvinten genom en andra pass med 1.5x frekvens (enkel approx)
    if (! bass)
    {
        juce::AudioBuffer<float> fifth (1, n); fifth.clear();
        for (int i = 0; i < n; ++i)
        {
            const double src = i * 1.4983;
            const int a = (int) src % n;
            fifth.setSample (0, i, buf.getSample (0, a) * 0.6f);
        }
        buf.addFrom (0, 0, fifth, 0, 0, n);
    }
    // 2 s tystnad + brus i slutet för att testa gaten
    for (int i = (int) (n * 0.85); i < n; ++i)
        buf.setSample (0, i, (rnd.nextFloat() * 2 - 1) * 0.00012f);
    return buf;
}

static bool renderOne (const juce::File& outDir, int program, const juce::String& fileName, bool bass)
{
    const double fs = 48000.0;
    DodProcessor proc;
    proc.setPlayConfigDetails (2, 2, fs, 256);
    proc.setCurrentProgram (program);
    proc.prepareToPlay (fs, 256);
    proc.syncCabinet();
    juce::Thread::sleep (400); // IR laddas i bakgrundstråd

    auto mono = makeRiff (fs, bass, 9.0f);
    juce::AudioBuffer<float> buf (2, mono.getNumSamples());
    buf.copyFrom (0, 0, mono, 0, 0, mono.getNumSamples());
    buf.copyFrom (1, 0, mono, 0, 0, mono.getNumSamples());

    juce::MidiBuffer midi;
    for (int start = 0; start < buf.getNumSamples(); start += 256)
    {
        const int len = juce::jmin (256, buf.getNumSamples() - start);
        juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), 2, start, len);
        proc.processBlock (view, midi);
    }

    float peak = 0; bool bad = false;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float s = buf.getSample (ch, i);
            if (! std::isfinite (s)) bad = true;
            peak = juce::jmax (peak, std::abs (s));
        }
    const int tailStart = (int) (buf.getNumSamples() * 0.97);
    const float tailRms = buf.getRMSLevel (0, tailStart, buf.getNumSamples() - tailStart);
    const float bodyRms = buf.getRMSLevel (0, (int) fs, (int) fs * 4);

    std::printf ("%-28s peak=%6.2f dBFS  rms=%6.2f dBFS  gate-svans=%7.1f dBFS  latens=%d  %s\n",
                 proc.getProgramName (program).toRawUTF8(),
                 juce::Decibels::gainToDecibels (peak), juce::Decibels::gainToDecibels (bodyRms),
                 juce::Decibels::gainToDecibels (tailRms, -150.0f), proc.getLatencySamples(), bad ? "NaN!" : "OK");

    juce::WavAudioFormat wav;
    auto f = outDir.getChildFile (fileName);
    f.deleteFile();
    std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), fs, 2, 24, {}, 0));
    if (w) { os.release(); w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples()); }
    return ! bad && peak < 4.0f;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : ".");
    outDir.createDirectory();

    bool ok = true;
    DodProcessor tmp;
    for (int i = 0; i < tmp.getNumPrograms(); ++i)
    {
        const bool bass = tmp.getProgramName (i).startsWith ("Bas");
        ok &= renderOne (outDir, i, juce::String::formatted ("%02d_", i)
                                     + juce::File::createLegalFileName (tmp.getProgramName (i).replace (" ", "_").replace (":", "")) + ".wav", bass);
    }

    // Skärmbild av GUI:t
    {
        DodProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::PNGImageFormat png;
        auto f = outDir.getChildFile ("dod_gui.png");
        f.deleteFile();
        juce::FileOutputStream fos (f);
        png.writeImageToStream (img, fos);
    }
    std::printf (ok ? "ALLA TESTER OK\n" : "TEST MISSLYCKADES\n");
    return ok ? 0 : 1;
}
