/* TWMPC: the engine the MPC wrapper drives (wrapper/engine.h), around the unchanged TRAUNWERK processor. AGPL-3.0, L'Cronx. */
#include "inst.h"
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <cmath>
#include <cstdarg>
#include <algorithm>
extern "C" {
#include "engine.h"
int mpc_engine_changed (void* inst, char* key, int len);
}
using namespace tw;

// ---------------------------------------------------------------- log
static std::string gLog; static std::mutex gLogMx; static long gLogBytes = 0;
extern "C" void tw_log (const char* fmt, ...)
{
    std::lock_guard<std::mutex> l (gLogMx);
    if (gLog.empty() || gLogBytes > 200000) return;
    FILE* f = fopen (gLog.c_str(), "a"); if (! f) return;
    struct timespec ts; clock_gettime (CLOCK_MONOTONIC, &ts);
    int n = fprintf (f, "[%6ld.%03ld] ", (long) ts.tv_sec, ts.tv_nsec / 1000000);
    va_list ap; va_start (ap, fmt); n += vfprintf (f, fmt, ap); va_end (ap);
    n += fprintf (f, "\n"); gLogBytes += n; fclose (f);
}
double nowMs() { struct timespec ts; clock_gettime (CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6; }
static std::vector<Inst*> gReg; static std::mutex gRegMx;
std::vector<Inst*>& registry() { return gReg; }
std::mutex& registryMx() { return gRegMx; }

// ---------------------------------------------------------------- the L'Cronx bank (data/presets/lcronx.txt)
struct BankKit { std::string name; float bpm = 120; std::string row[8]; std::vector<std::tuple<int, int, float>> v; std::vector<std::pair<std::string, float>> g; std::vector<std::tuple<int, int, float>> m; };
static std::vector<BankKit> gBank; static bool gBankRead = false;
static const char* const kEnVoice[8] { "KICK", "SNARE", "CLAP", "HAT", "OPEN", "TOM", "WOOD", "BELL" };
static const char* const kOrigEn[10] { "Init", "Moss Minimal", "Drum Women", "Steeg Sawmill", "Bell Runners", "Avalanche Slope", "Mycelium Web", "Compost", "Krippenstein Breaks", "Traun Falls" };
static int voiceOf (const std::string& s) { for (int i = 0; i < 8; ++i) if (s == kEnVoice[i]) return i; return -1; }
static int vparamOf (const std::string& s) { for (int i = 0; i < numVoiceParams; ++i) if (s == voiceSpecs[i].id) return i; return -1; }
void loadBank (const std::string& dir)
{
    if (gBankRead) return; gBankRead = true;
    FILE* f = fopen ((dir + "/presets/lcronx.txt").c_str(), "r"); if (! f) { tw_log ("no L'Cronx bank"); return; }
    char line[256]; int r = 0;
    while (fgets (line, sizeof line, f))
    {
        char a[64], b[64]; float x;
        line[strcspn (line, "\r\n")] = 0;
        if (! strncmp (line, "preset ", 7)) { gBank.push_back ({}); gBank.back().name = line + 7; r = 0; }
        else if (gBank.empty()) continue;
        else if (sscanf (line, "bpm %f", &x) == 1) gBank.back().bpm = x;
        else if (sscanf (line, "row %63s", a) == 1) { if (r < 8) gBank.back().row[r++] = a; }
        else if (sscanf (line, "v %63s %63s %f", a, b, &x) == 3) { int v = voiceOf (a), p = vparamOf (b); if (v >= 0 && p >= 0) gBank.back().v.push_back ({ v, p, x }); }
        else if (sscanf (line, "g %63s %f", a, &x) == 2) gBank.back().g.push_back ({ a, x });
        else if (sscanf (line, "m %63s %63s %f", a, b, &x) == 3) { int v = voiceOf (a), w = voiceOf (b); if (v >= 0 && w >= 0) gBank.back().m.push_back ({ v, w, x }); }
    }
    fclose (f);
}
int factoryCount() { return (int) Presets::all().size(); }
int bankCount() { return (int) gBank.size(); }
std::string presetTitle (int i)
{
    if (i < 0) return "";
    if (i < factoryCount()) return i < 10 ? kOrigEn[i] : Presets::all()[(size_t) i].name;
    i -= factoryCount(); return i < bankCount() ? gBank[(size_t) i].name : "";
}

// ---------------------------------------------------------------- an instance
Inst::Inst (const std::string& d) : dir (d)
{
    for (auto& c : changed) c.store (0);
    buf.setSize (2, 512); midi.ensureSize (2048);
    proc.setPlayHead (&clock);
    proc.apvts.onChange = [this] (int i)
    {
        const bool host = fromHost.load() == i;
        if (! host) changed[H_ORIG + i].store (1);
        const int v = i / (numVoiceParams + 2), p = i % (numVoiceParams + 2);
        if (i < numVoices * (numVoiceParams + 2) && v == proc.selectedVoice && p < numVoiceParams) changed[H_SEL0 + p].store (1);
    };
    proc.prepareToPlay (44100.0, 512);
    presetName = presetTitle (proc.getCurrentProgram()); preset = proc.getCurrentProgram();
    readLast();
    worker = std::thread ([this]
    {
        for (;;)
        {
            std::function<void()> f;
            { std::unique_lock<std::mutex> l (jobMx); jobCv.wait (l, [this] { return quit || ! jobs.empty(); }); if (quit) return; f = std::move (jobs.front()); jobs.pop_front(); }
            f();
        }
    });
}
Inst::~Inst()
{
    { std::lock_guard<std::mutex> l (jobMx); quit = true; } jobCv.notify_all();
    if (worker.joinable()) worker.join();
}
void Inst::post (std::function<void()> f) { { std::lock_guard<std::mutex> l (jobMx); jobs.push_back (std::move (f)); } jobCv.notify_one(); }

void Inst::setNorm (int i, float n)
{
    fromHost = i; proc.apvts.at (i)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n)); fromHost = -1;
}
void Inst::uiNorm (int i, float n) { proc.apvts.at (i)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n)); }
void Inst::selChanged() { for (int p = 0; p < numVoiceParams; ++p) changed[H_SEL0 + p].store (1); }
void Inst::sel (int v) { v = juce::jlimit (0, 7, v); if (v != proc.selectedVoice) { proc.selectedVoice = v; selChanged(); } }

void Inst::say (const std::string& m, double secs) { std::lock_guard<std::mutex> l (nameMx); msg = m; msgUntil = nowMs() + secs * 1000; ++msgRev; }
std::string Inst::getMsg() { std::lock_guard<std::mutex> l (nameMx); return nowMs() < msgUntil ? msg : std::string(); }
std::string Inst::getPresetName() { std::lock_guard<std::mutex> l (nameMx); return presetName; }

void Inst::scrub (float p)
{
    scrubPos = (int) (juce::jlimit (0.0f, 1.0f, p) * 10000.0f);
    if (scrubPosted.exchange (1)) return;
    post ([this] { scrubPosted = 0; const int n = proc.getTrailSize(); if (n > 0) proc.scrubTrail ((float) scrubPos.load() / 10000.0f * (float) (n - 1)); changed[H_TRAIL].store (1); });
}

// ---------------------------------------------------------------- presets
void Inst::loadPreset (int i)
{
    const int n = factoryCount() + bankCount(); if (i < 0 || i >= n) return;
    if (i < factoryCount()) proc.applyPreset (i);
    else
    {
        const auto& k = gBank[(size_t) (i - factoryCount())];
        proc.applyPreset (0);                      // every setting back to the original's defaults first
        for (int v = 0; v < 8; ++v)
        {
            const auto& r = k.row[v]; const int len = r.empty() ? numSteps : std::min ((int) r.size(), numSteps);
            proc.setLength (v, len);
            for (int s = 0; s < numSteps; ++s) proc.setStep (v, s, s < (int) r.size() ? (r[(size_t) s] == 'X' ? 2 : r[(size_t) s] == 'x' ? 1 : 0) : 0);
        }
        proc.setParam (id::bpm, k.bpm);
        for (auto& [pid, x] : k.g) proc.setParam (pid, x);
        for (auto& [v, p, x] : k.v) proc.setParam (voiceParamId (v, p), x);
        for (auto& [a, b, w] : k.m) proc.setMyzel (a, b, w);
    }
    { std::lock_guard<std::mutex> l (nameMx); presetName = presetTitle (i); }
    preset = i; changed[H_PRESET].store (1);
}
static void mkdirs (const std::string& p) { for (size_t i = 1; i <= p.size(); ++i) if (i == p.size() || p[i] == '/') mkdir (p.substr (0, i).c_str(), 0755); }
std::vector<PresetFile> Inst::userList() const
{
    std::vector<PresetFile> out; const std::string d = dir + "/user/presets";
    if (DIR* dp = opendir (d.c_str())) { while (auto* e = readdir (dp)) { std::string n = e->d_name; if (n.size() > 6 && n[0] != '.' && n.substr (n.size() - 6) == ".twmpc") out.push_back ({ n.substr (0, n.size() - 6), d + "/" + n }); } closedir (dp); }
    std::sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.name < b.name; });
    return out;
}
std::string Inst::saveUser()
{
    const std::string d = dir + "/user/presets"; mkdirs (d);
    for (int i = 1; i < 100000; ++i)
    {
        char n[32]; snprintf (n, sizeof n, "KIT %03d", i); const std::string p = d + "/" + n + ".twmpc"; struct stat st;
        if (! stat (p.c_str(), &st)) continue;
        { std::lock_guard<std::mutex> l (nameMx); presetName = n; } preset = -1;
        const std::string s = buildState(), t = p + ".part";
        FILE* f = fopen (t.c_str(), "wb"); if (! f) { say ("can't write to the plugin folder"); return ""; }
        const bool ok = fwrite (s.data(), 1, s.size(), f) == s.size() && ! fflush (f) && ! fsync (fileno (f)); fclose (f);
        if (! ok || rename (t.c_str(), p.c_str())) { unlink (t.c_str()); say ("no room to save"); return ""; }
        say (std::string ("saved ") + n); return n;
    }
    return "";
}
static bool readAll (const std::string& p, std::string& out) { FILE* f = fopen (p.c_str(), "rb"); if (! f) return false; char b[65536]; size_t n; while ((n = fread (b, 1, sizeof b, f)) > 0) out.append (b, n); fclose (f); return true; }
bool Inst::loadUser (const std::string& p)
{
    std::string s; if (! readAll (p, s)) return false;
    applyState (s.c_str());
    std::string n = p.substr (p.rfind ('/') + 1); n = n.substr (0, n.size() - 6);
    { std::lock_guard<std::mutex> l (nameMx); presetName = n; } preset = -1; return true;
}
void Inst::stepPreset (int d)
{
    post ([this, d]
    {
        const auto u = userList(); const int a = factoryCount() + bankCount(), n = a + (int) u.size();
        int cur = preset; if (cur < 0) { const auto nm = getPresetName(); cur = 0; for (size_t i = 0; i < u.size(); ++i) if (u[i].name == nm) cur = a + (int) i; }
        cur = ((cur + d) % n + n) % n;
        if (cur < a) loadPreset (cur); else loadUser (u[(size_t) (cur - a)].path);
    });
}

// ---------------------------------------------------------------- project state: the original's own XML, with one child for the port
std::string Inst::buildState()
{
    juce::MemoryBlock mb; proc.getStateInformation (mb);
    // JUCE's binary form is an 8-byte header and the XML text
    std::string s; if (mb.getSize() > 9) { s.assign (static_cast<const char*> (mb.getData()) + 8, mb.getSize() - 8); s.resize (strlen (s.c_str())); }
    const size_t e = s.rfind ("</PARAMS>"); if (e == std::string::npos) return s;
    juce::XmlElement x ("TWMPC"); x.setAttribute ("preset", juce::String::fromUTF8 (getPresetName().c_str())); x.setAttribute ("index", preset.load());
    const auto t = x.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()).toStdString();
    s.insert (e, t); return s;
}
void Inst::applyState (const char* xml)
{
    auto el = juce::parseXML (juce::String::fromUTF8 (xml)); if (el == nullptr) return;
    juce::String nm; int idx = -1;
    if (auto* x = el->getChildByName ("TWMPC")) { nm = x->getStringAttribute ("preset"); idx = x->getIntAttribute ("index", -1); el->removeChildElement (x, true); }
    juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary (*el, mb);
    proc.setStateInformation (mb.getData(), (int) mb.getSize());
    { std::lock_guard<std::mutex> l (nameMx); presetName = nm.isEmpty() ? presetTitle (proc.getCurrentProgram()) : nm.toStdString(); }
    preset = idx; for (auto& c : changed) c.store (1); changed[H_INST].store (0);
}

// ---------------------------------------------------------------- the folder browser
static bool isAudio (const std::string& n)
{
    const auto d = n.rfind ('.'); if (d == std::string::npos) return false; std::string e = n.substr (d + 1); for (auto& c : e) c = (char) tolower (c);
    return e == "wav" || e == "aif" || e == "aiff" || e == "flac" || e == "ogg" || e == "mp3";
}
static std::vector<Browser::Ent> listDrives()
{
    std::vector<Browser::Ent> t; std::vector<std::string> seen;
    auto add = [&] (const std::string& label, const std::string& p)
    {
        struct stat st; char rp[4096]; if (stat (p.c_str(), &st) || ! S_ISDIR (st.st_mode) || ! realpath (p.c_str(), rp)) return;
        for (auto& s : seen) if (s == rp) return; seen.push_back (rp);
        std::string l = label; int k = 2; for (size_t i = 0; i < t.size(); ++i) if (t[i].name == l) { l = label + " " + std::to_string (k++); i = (size_t) -1; }
        t.push_back ({ l, true, p });
    };
    if (const char* e = getenv ("TWMPC_TEST_DRIVES")) { add ("INTERNAL", std::string (e) + "/internal"); add ("SSD", std::string (e) + "/ssd"); return t; }
    add ("INTERNAL", "/sdcard"); if (t.empty()) add ("INTERNAL", "/nvme"); if (t.empty()) add ("INTERNAL", "/media/az01-internal");
    if (FILE* f = fopen ("/proc/mounts", "r"))
    {
        char line[1024], dev[256], mp[512], fs[64];
        while (fgets (line, sizeof line, f))
        {
            if (sscanf (line, "%255s %511s %63s", dev, mp, fs) != 3) continue;
            static const char* const ok[] { "vfat", "exfat", "ntfs", "ntfs3", "fuseblk", "ext4", "ext3", "ext2", "f2fs", "hfsplus" };
            static const char* const at[] { "/media", "/mnt", "/run/media", "/sdcard", "/storage", "/nvme" };
            bool a = false, b = false; for (auto* x : ok) a = a || ! strcmp (fs, x); for (auto* x : at) b = b || ! strncmp (mp, x, strlen (x));
            if (! a || ! b) continue;
            for (char* q = mp; *q; ++q) if (! strncmp (q, "\\040", 4)) { *q = ' '; memmove (q + 1, q + 4, strlen (q + 4) + 1); }
            const char* bn = strrchr (mp, '/'); add (bn && bn[1] ? bn + 1 : mp, mp);
        }
        fclose (f);
    }
    return t;
}
std::string Inst::brKey() const { return br.mode == Browser::Sample ? "S" + std::to_string (br.voice) : br.mode == Browser::Imprint ? "A" : "P"; }
void Inst::openBrowser (int mode)
{
    { std::lock_guard<std::mutex> l (br.mx); br.mode = mode; br.voice = proc.selectedVoice; br.path.clear(); br.fulls.clear(); br.list.clear(); br.sel = 0; br.top = 0; br.confirm = 0;
      const auto it = lastDir.find (brKey());
      if (it != lastDir.end()) for (auto& [n, f] : it->second) { struct stat st; if (mode != Browser::Preset && (stat (f.c_str(), &st) || ! S_ISDIR (st.st_mode))) break; br.path.push_back (n); br.fulls.push_back (f); }
      if (mode == Browser::Preset && br.path.empty()) { br.path.push_back ("TRAUNWERK"); br.fulls.push_back ("0"); } }
    wheelAcc = 0; view = 1; changed[H_VIEW].store (1); rescan();
}
void Inst::closeBrowser() { hear (false); saveLast(); br.mode = Browser::None; view = 0; changed[H_VIEW].store (1); }
void Inst::rescan()
{
    br.busy = true;
    post ([this]
    {
        std::vector<Browser::Ent> t; std::string full; int mode; size_t depth; std::string top;
        { std::lock_guard<std::mutex> l (br.mx); mode = br.mode; depth = br.path.size(); full = br.fulls.empty() ? "" : br.fulls.back(); if (depth) top = br.path[0]; }
        if (mode == Browser::Preset)
        {
            if (! depth) { t.push_back ({ "TRAUNWERK", true, "0" }); t.push_back ({ "L'CRONX", true, "1" }); t.push_back ({ "USER", true, "2" }); }
            else if (top == "TRAUNWERK") for (int i = 0; i < factoryCount(); ++i) t.push_back ({ presetTitle (i), false, "" });
            else if (top == "L'CRONX") for (int i = 0; i < bankCount(); ++i) t.push_back ({ presetTitle (factoryCount() + i), false, "" });
            else for (auto& u : userList()) t.push_back ({ u.name, false, u.path });
        }
        else if (! depth) t = listDrives();
        else if (DIR* d = opendir (full.c_str()))
        {
            while (auto* e = readdir (d))
            {
                if (e->d_name[0] == '.' || t.size() >= 20000) continue;
                const std::string p = full + (full.back() == '/' ? "" : "/") + e->d_name; bool isDir = e->d_type == DT_DIR;
                if (e->d_type == DT_UNKNOWN || e->d_type == DT_LNK) { struct stat st; if (stat (p.c_str(), &st)) continue; isDir = S_ISDIR (st.st_mode); }
                if (isDir || isAudio (e->d_name)) t.push_back ({ e->d_name, isDir, p });
            }
            closedir (d);
            std::sort (t.begin(), t.end(), [] (auto& a, auto& b) { if (a.dir != b.dir) return a.dir; const int c = strcasecmp (a.name.c_str(), b.name.c_str()); return c ? c < 0 : a.name < b.name; });
        }
        std::lock_guard<std::mutex> l (br.mx);
        const std::string now = br.fulls.empty() ? "" : br.fulls.back(); if (br.mode != mode || br.path.size() != depth || now != full) return;   // moved on meanwhile
        br.list = std::move (t); br.sel = std::min (br.sel, std::max (0, (int) br.list.size() - 1)); br.busy = false;
    });
}
void Inst::enter (int i)
{
    { std::lock_guard<std::mutex> l (br.mx); if (i < 0 || i >= (int) br.list.size() || ! br.list[(size_t) i].dir) return;
      br.path.push_back (br.list[(size_t) i].name); br.fulls.push_back (br.list[(size_t) i].full); br.list.clear(); br.sel = 0; br.top = 0; br.confirm = 0; }
    rescan();
}
void Inst::jump (int depth)
{
    hear (false);
    { std::lock_guard<std::mutex> l (br.mx); if (depth < 0 || depth >= (int) br.path.size()) return; br.path.resize ((size_t) depth); br.fulls.resize ((size_t) depth); br.list.clear(); br.sel = 0; br.top = 0; br.confirm = 0; }
    rescan();
}
void Inst::up()
{
    std::string from; { std::lock_guard<std::mutex> l (br.mx); if (br.path.empty()) return; from = br.path.back(); }
    jump ((int) br.path.size() - 1);
    post ([this, from] { std::lock_guard<std::mutex> l (br.mx); for (size_t i = 0; i < br.list.size(); ++i) if (br.list[i].name == from) br.sel = (int) i; });   // back on the folder it came from
}
void Inst::saveLast()
{
    { std::lock_guard<std::mutex> l (br.mx); auto& t = lastDir[brKey()]; t.clear(); for (size_t i = 0; i < br.path.size(); ++i) t.push_back ({ br.path[i], br.fulls[i] }); }
    const auto copy = lastDir;
    post ([this, copy] { mkdirs (dir + "/user"); if (FILE* f = fopen ((dir + "/user/folders.txt").c_str(), "w")) { for (auto& [k, v] : copy) { fprintf (f, "%s", k.c_str()); for (auto& [n, p] : v) fprintf (f, "\t%s\t%s", n.c_str(), p.c_str()); fprintf (f, "\n"); } fclose (f); } });
}
void Inst::readLast()
{
    std::string s; if (! readAll (dir + "/user/folders.txt", s)) return;
    size_t a = 0; while (a < s.size()) { size_t e = s.find ('\n', a); if (e == std::string::npos) e = s.size(); std::vector<std::string> t; size_t b = a; while (b <= e) { size_t c = std::min (e, s.find ('\t', b)); t.push_back (s.substr (b, c - b)); b = c + 1; }
        for (size_t i = 1; i + 1 < t.size(); i += 2) lastDir[t[0]].push_back ({ t[i], t[i + 1] }); a = e + 1; }
}
void Inst::loadSelected()
{
    Browser::Ent e; int mode, i; std::string top;
    { std::lock_guard<std::mutex> l (br.mx); i = br.sel; if (i < 0 || i >= (int) br.list.size()) return; e = br.list[(size_t) i]; mode = br.mode; if (! br.path.empty()) top = br.path[0]; }
    if (e.dir) { enter (i); return; }
    const int v = br.voice;
    closeBrowser();
    if (mode == Browser::Preset)
    {
        if (top == "USER") post ([this, e] { if (! loadUser (e.full)) say ("can't read " + e.name); });
        else { const int n = i + (top == "L'CRONX" ? factoryCount() : 0); post ([this, n] { loadPreset (n); }); }
        return;
    }
    say (mode == Browser::Imprint ? "listening to " + e.name + " ..." : "loading " + e.name + " ...", 60);
    post ([this, e, mode, v]
    {
        bool ok;
        if (mode == Browser::Imprint) ok = proc.loadAbdruck (juce::File (juce::String::fromUTF8 (e.full.c_str())));
        else ok = proc.loadVoiceSample (v, juce::File (juce::String::fromUTF8 (e.full.c_str())));
        if (ok) say ("", 0); else say (mode == Browser::Imprint ? "not enough hits in that recording" : "can't read that file");
        changed[H_PRESET].store (1);
    });
}
void Inst::hear (bool on)
{
    clipOn = false;
    if (! on) return;
    std::string p; { std::lock_guard<std::mutex> l (br.mx); if (br.sel < 0 || br.sel >= (int) br.list.size() || br.list[(size_t) br.sel].dir) return; p = br.list[(size_t) br.sel].full; }
    clipOn = true;
    post ([this, p]
    {
        if (! clipOn) return;
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (juce::String::fromUTF8 (p.c_str())))); if (r == nullptr || r->lengthInSamples <= 0) { say ("can't read that file"); return; }
        const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 20)); juce::AudioBuffer<float> b ((int) std::max (1u, r->numChannels), n); r->read (&b, 0, n, 0, true, true);
        auto c = std::make_shared<Clip>(); c->rate = r->sampleRate; c->d.resize ((size_t) n * 2);
        for (int i = 0; i < n; ++i) { c->d[(size_t) i * 2] = b.getSample (0, i); c->d[(size_t) i * 2 + 1] = b.getSample (b.getNumChannels() > 1 ? 1 : 0, i); }
        clipKeep.erase (std::remove_if (clipKeep.begin(), clipKeep.end(), [] (auto& q) { return q.use_count() <= 1; }), clipKeep.end()); clipKeep.push_back (c);
        const juce::SpinLock::ScopedLockType l (clipLock); clip = c; clipPos = 0;
    });
}
void Inst::wheelStep (int d)
{
    if (br.mode == Browser::None) return;
    std::lock_guard<std::mutex> l (br.mx); const int n = (int) br.list.size(); if (! n) return;
    br.sel = juce::jlimit (0, n - 1, br.sel + d); br.confirm = 0;
    if (br.sel < br.top) br.top = (float) br.sel; if (br.sel > br.top + 7) br.top = (float) (br.sel - 7);
}

// ---------------------------------------------------------------- the wrapper's calls
static std::map<std::string, int>& keyMap() { static std::map<std::string, int> m; if (m.empty()) for (int i = 0; i < kHost; ++i) m[kHostKeys[i]] = i; return m; }
static int selOrig (Inst& s, int p) { return s.proc.selectedVoice * (numVoiceParams + 2) + p; }

static void* create (const char* d)
{
    const std::string dir = d ? d : "."; { std::lock_guard<std::mutex> l (gLogMx); if (gLog.empty()) { mkdirs (dir + "/user"); gLog = dir + "/user/twmpc.log"; if (FILE* f = fopen (gLog.c_str(), "w")) fclose (f); else gLog.clear(); } }
    tw_log ("TWMPC " TWMPC_VERSION ", data folder %s", dir.c_str());
    keyMap(); loadBank (dir);
    auto* s = new Inst (dir);
    { std::lock_guard<std::mutex> l (gRegMx); int used = 0; for (auto* o : gReg) if (o->id >= 0) used |= 1 << o->id; s->id = -1; for (int i = 0; i < NIDS; ++i) if (! (used >> i & 1)) { s->id = i; break; } gReg.push_back (s); }
    screen_start();
    return s;
}
static void destroy (void* p)
{
    auto* s = static_cast<Inst*> (p); bool last;
    { std::lock_guard<std::mutex> l (gRegMx); gReg.erase (std::remove (gReg.begin(), gReg.end(), s), gReg.end()); last = gReg.empty(); }
    if (last) screen_stop();
    delete s;
}
static void midiIn (void* p, const uint8_t* m, int n) { auto* s = static_cast<Inst*> (p); if (n >= 3) s->midi.addEvent (m, 3, 0); }

static bool pageKnob (Inst& s, int h)   // the Q-Links of the pages that can open the browser
{
    const int pg = s.uiPage; if (h >= H_SEL0 && h < H_TRAIL) return pg == 1 || pg == 2; if (h < H_ORIG) return false;
    const auto& k = s.proc.apvts.idAt (h - H_ORIG);
    if (pg == 0) return k.endsWith ("_level"); if (pg == 6) return k == "groove" || k == "swing"; if (pg == 9) return k == "drive" || k == "master" || k == "bpm"; return false;
}
static void setParam (void* p, const char* key, const char* val)
{
    auto& s = *static_cast<Inst*> (p);
    if (! strcmp (key, "state")) { s.applyState (val); return; }
    const auto it = keyMap().find (key); if (it == keyMap().end()) return;
    const int h = it->second; const float x = (float) atof (val);
    if (h == H_INST || h == H_VIEW) { s.changed[h].store (1); return; }                                   // the plugin's own: put back
    if (h == H_WHEEL)
    {
        const float d = x - s.wheel; s.wheel = x;
        if (std::abs (d) > 1e-4f && std::abs (d) < 40 && s.fingers <= 0 && s.br.mode != Browser::None) s.wheelAcc = s.wheelAcc + d;
        if (x < 15 || x > 85) { s.wheel = 50; s.changed[h].store (1); }
        return;
    }
    if (h == H_PRESET) { const int i = (int) std::lround (x); if (i != s.preset) { s.preset = i; s.post ([&s, i] { s.loadPreset (i); }); } return; }
    if (h == H_TRAIL) { s.scrub (x); return; }
    const int o = h < H_TRAIL ? selOrig (s, h - H_SEL0) : h - H_ORIG;
    if (s.br.mode != Browser::None && s.fingers <= 0 && pageKnob (s, h))                                  // list open: a Q-Link or the wheel moves the list
    {
        const float d = x - s.proc.apvts.at (o)->getValue();
        if (std::abs (d) < 0.03f) { if (std::abs (d) > 1e-5f) s.wheelAcc = s.wheelAcc + (d > 0 ? 1.0f : -1.0f); s.changed[h].store (1); return; }
    }
    if (h < H_TRAIL) { s.fromHost = -1; s.uiNorm (o, x); s.changed[h].store (0); return; }                 // through the selected voice: the voice's own parameter follows
    auto* prm = s.proc.apvts.at (o);
    if (prm->isDiscrete() || dynamic_cast<juce::AudioParameterInt*> (prm) != nullptr) s.setNorm (o, prm->convertTo0to1 (x)); else s.setNorm (o, x);
}
std::string fmtParam (Inst& s, int o)
{
    auto* prm = s.proc.apvts.at (o); const float x = s.proc.apvts.valueAt (o); const auto& r = prm->getNormalisableRange(); const float w = r.end - r.start; char b[48];
    if (dynamic_cast<juce::AudioParameterBool*> (prm)) return x > 0.5f ? "ON" : "OFF";
    if (dynamic_cast<juce::AudioParameterChoice*> (prm)) { const auto id = s.proc.apvts.idAt (o); static const char* const tg[] { "PATTERN", "SOUND", "ALL" }; return id == "rndTarget" ? tg[juce::jlimit (0, 2, (int) x)] : myzelDivNames[(int) x].toStdString(); }
    const bool whole = s.proc.apvts.idAt (o) == "bpm" || s.proc.apvts.idAt (o) == "thresh";
    snprintf (b, sizeof b, "%.*f", whole || w >= 100 ? 0 : w >= 30 ? 1 : 2, x); if (! strcmp (b, "-0.00") || ! strcmp (b, "-0.0")) memmove (b, b + 1, strlen (b));
    std::string t = b; const auto u = prm->getLabel(); if (u.isNotEmpty() && u != "bpm") t += " " + u.toStdString(); return t;
}
static int put (char* b, int n, const std::string& s) { return snprintf (b, (size_t) n, "%s", s.c_str()); }
static int getParam (void* p, const char* key, char* b, int n)
{
    auto& s = *static_cast<Inst*> (p); std::string k = key;
    if (k == "state_size") { std::lock_guard<std::mutex> l (s.stateMx); s.stateText = s.buildState(); return snprintf (b, (size_t) n, "%zu", s.stateText.size()); }
    if (k == "state") { std::lock_guard<std::mutex> l (s.stateMx); if (s.stateText.empty()) s.stateText = s.buildState(); if ((int) s.stateText.size() >= n) return 0; memcpy (b, s.stateText.c_str(), s.stateText.size() + 1); const int r = (int) s.stateText.size(); s.stateText.clear(); s.stateText.shrink_to_fit(); return r; }
    if (k.compare (0, 7, "preset:") == 0) return put (b, n, presetTitle (atoi (key + 7)));
    bool disp = false; if (k.size() > 8 && k.compare (k.size() - 8, 8, "_display") == 0) { k.resize (k.size() - 8); disp = true; }
    const auto it = keyMap().find (k); if (it == keyMap().end()) return 0; const int h = it->second;
    if (h == H_INST) return disp ? 0 : snprintf (b, (size_t) n, "%d", s.id < 0 ? 0 : s.id);
    if (h == H_VIEW) return disp ? 0 : snprintf (b, (size_t) n, "%d", s.view.load());
    if (h == H_WHEEL) return disp ? put (b, n, "LIST") : snprintf (b, (size_t) n, "%g", s.wheel.load());
    if (h == H_PRESET) return disp ? put (b, n, s.getPresetName()) : snprintf (b, (size_t) n, "%d", std::max (0, s.preset.load()));
    if (h == H_TRAIL) { const int c = s.proc.getTrailSize(); return disp ? put (b, n, c ? std::to_string (juce::roundToInt (s.proc.getTrailPos()) + 1) + " / " + std::to_string (c) : "none") : snprintf (b, (size_t) n, "%g", c > 1 ? s.proc.getTrailPos() / (float) (c - 1) : 0.0f); }
    const int o = h < H_TRAIL ? selOrig (s, h - H_SEL0) : h - H_ORIG;
    if (disp) return put (b, n, fmtParam (s, o));
    auto* prm = s.proc.apvts.at (o);
    if (h >= H_ORIG && (prm->isDiscrete() || dynamic_cast<juce::AudioParameterInt*> (prm) != nullptr)) return snprintf (b, (size_t) n, "%d", juce::roundToInt (s.proc.apvts.valueAt (o)));
    return snprintf (b, (size_t) n, "%g", prm->getValue());
}
static void songPos (void* p, double ppq, double bpm, int playing, int)
{
    auto& s = *static_cast<Inst*> (p); s.reportLeft = 6;
    s.clock.valid = bpm > 0; s.clock.bpm = bpm; s.clock.ppq = ppq; s.clock.playing = playing && ppq >= 0;
}
static void render (void* p, int16_t* out, int n)
{
    auto& s = *static_cast<Inst*> (p);
    float* ch[2] { s.buf.getWritePointer (0), s.buf.getWritePointer (1) };
    juce::AudioBuffer<float> b (ch, 2, n);
    s.proc.processBlock (b, s.midi); s.midi.clear();
    if (s.clock.playing) s.clock.ppq += n * s.clock.bpm / 60.0 / 44100.0;
    if (s.clipOn || s.clipGain > 0)
    {
        const juce::SpinLock::ScopedTryLockType l (s.clipLock);
        if (l.isLocked() && s.clip != nullptr)
        {
            const auto& d = s.clip->d; const double r = s.clip->rate / 44100.0; const int len = (int) d.size() / 2;
            for (int i = 0; i < n; ++i)
            {
                s.clipGain = juce::jlimit (0.0f, 0.8f, s.clipGain + (s.clipOn ? 0.004f : -0.004f)); const int a = (int) s.clipPos; if (a + 1 >= len) { s.clipGain = 0; break; }
                const float f = (float) (s.clipPos - a); for (int c = 0; c < 2; ++c) ch[c][i] += s.clipGain * (d[(size_t) a * 2 + (size_t) c] * (1 - f) + d[(size_t) a * 2 + 2 + (size_t) c] * f); s.clipPos += r;
            }
            if (! s.clipOn && s.clipGain <= 0) s.clip.reset();
        }
    }
    for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) out[i * 2 + c] = (int16_t) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, ch[c][i]) * 32767.0f);
}
extern "C" int mpc_engine_changed (void* p, char* key, int len)
{
    auto& s = *static_cast<Inst*> (p); if (s.reportLeft <= 0) return 0;
    for (int i = 0; i < kHost; ++i) if (s.changed[i].load (std::memory_order_relaxed) && s.changed[i].exchange (0)) { --s.reportLeft; snprintf (key, (size_t) len, "%s", kHostKeys[i]); return 1; }
    return 0;
}
static const mpc_engine_t kApi { create, destroy, midiIn, setParam, getParam, render, nullptr, songPos };
extern "C" const mpc_engine_t* mpc_engine (void) { return &kApi; }
