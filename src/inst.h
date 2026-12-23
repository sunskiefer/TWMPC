/* TWMPC: one instance: the original processor plus what the port adds (host parameters, browser, presets, preview). AGPL-3.0. */
#pragma once
#include "PluginProcessor.h"
#include "Presets.h"
#include "twmpc.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/* host parameters: the port's own first, then the original's 133 in their order. Never reorder (params.lock) */
enum { H_INST, H_VIEW, H_WHEEL, H_PRESET, H_SEL0, H_TRAIL = H_SEL0 + tw::numVoiceParams, H_ORIG };
constexpr int kOrig = 133, kHost = H_ORIG + kOrig;
extern const char* const kHostKeys[kHost];

struct HostClock : juce::AudioPlayHead
{
    double ppq = 0, bpm = 0; bool playing = false, valid = false;
    juce::Optional<PositionInfo> getPosition() const override
    {
        if (! valid) return {};
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p;
    }
};

struct PresetFile { std::string name; std::string path; };   // L'CRONX bank entries keep their text in `path`

struct Browser
{
    enum Mode { None, Sample, Imprint, Preset };
    std::atomic<int> mode { None };
    int voice = 0;
    std::vector<std::string> path;                 // names shown on the path; [0] under DRIVES is a drive
    struct Ent { std::string name; bool dir; std::string full; };
    std::mutex mx;                                 // guards the list (filled by the worker)
    std::vector<Ent> list;
    std::vector<std::string> fulls;                // full path of each part of `path`
    int sel = 0; float top = 0;
    std::atomic<bool> busy { false };
    int confirm = 0;
};

struct Inst
{
    Inst (const std::string& dataDir);
    ~Inst();

    TraunwerkProcessor proc;
    HostClock clock;
    std::string dir;
    int id = 0;

    // host side
    std::atomic<uint8_t> changed[kHost];
    std::atomic<int> fromHost { -1 };
    std::atomic<int> view { 0 };
    std::atomic<float> wheel { 50.0f }, wheelAcc { 0.0f };
    std::atomic<int> fingers { 0 };
    std::atomic<int> uiPage { -1 };
    int reportLeft = 0;
    void setNorm (int origIndex, float n);         // from the host
    void uiNorm (int origIndex, float n);          // from the screen
    void sel (int v);
    void selChanged();

    // audio
    juce::AudioBuffer<float> buf; juce::MidiBuffer midi;
    struct Clip { std::vector<float> d; double rate = 44100; };
    juce::SpinLock clipLock; std::shared_ptr<Clip> clip; double clipPos = 0; std::atomic<bool> clipOn { false }; float clipGain = 0;
    std::vector<std::shared_ptr<Clip>> clipKeep;

    // jobs: everything that can take time, off the audio and the screen
    std::thread worker; std::mutex jobMx; std::condition_variable jobCv; std::deque<std::function<void()>> jobs; bool quit = false;
    void post (std::function<void()> f);
    std::atomic<int> scrubPos { -1 }, scrubPosted { 0 };
    void scrub (float pos01);

    // presets
    std::atomic<int> preset { 9 };                 // index over ORIGINAL + L'CRONX; -1 while a user kit is loaded
    std::mutex nameMx; std::string presetName;
    std::string getPresetName();
    void loadPreset (int index);                   // worker
    bool loadUser (const std::string& path);       // worker
    std::string saveUser();                        // worker
    void stepPreset (int d);
    std::vector<PresetFile> userList() const;

    // message line (loading, errors)
    std::string msg; std::atomic<int> msgRev { 0 }; double msgUntil = 0;
    void say (const std::string& m, double secs = 4);
    std::string getMsg();

    // browser
    Browser br;
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> lastDir;   // key -> path (name, full)
    std::string brKey() const;
    void openBrowser (int mode);
    void closeBrowser();
    void rescan();
    void enter (int i);
    void up();
    void jump (int depth);
    void loadSelected();
    void hear (bool on);
    void wheelStep (int d);
    void saveLast(); void readLast();

    // state
    std::string buildState();
    void applyState (const char* xml);
    std::mutex stateMx; std::string stateText;
};

int factoryCount(); int bankCount();
std::string presetTitle (int index);
void loadBank (const std::string& dir);
double nowMs();
std::vector<Inst*>& registry(); std::mutex& registryMx();
std::string fmtParam (Inst&, int origIndex);
