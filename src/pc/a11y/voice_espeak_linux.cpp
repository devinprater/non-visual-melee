/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The voices on Linux: eSpeak NG, rendered to memory on the voices' worker.
 *
 * Prism's Linux backends (Speech Dispatcher, Orca, Spiel) cannot render a
 * line to memory, which the voices need (ADR-0008), so a11y.cmake's Linux
 * branch builds this file and names it to the bridge with
 * A11Y_ESPEAK_VOICES. The screen reader itself still speaks through Prism.
 *
 * eSpeak NG has one synthesizer per process, so the two instances are the
 * voice and rate each last asked for, applied before each of its renders.
 * Every call comes from the worker that opened it. */
#include "screen_reader_bridge.hpp"

#include <espeak-ng/speak_lib.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace a11y {
namespace {

/* espeak's own range in words a minute, and its normal speed. */
constexpr int kSlowestRate = 80;
constexpr int kNormalRate = 175;
constexpr int kFastestRate = 450;
/* Below this the samples count as silence when trimming each end. */
constexpr float kTrimLevel = 0.004f;
/* The variant that makes an English voice's female entry. */
constexpr const char* kFemaleVariant = "+f3";

struct EspeakVoice {
    VoiceInfo info;
    std::string spec; /* what espeak_SetVoiceByName takes: name with any variant */
};

struct Instance {
    int voice = -1;
    int rate = kNormalRate;
};

/* "en-us" -> "en-US", as the voices' rows and their defaults write it. */
std::string tidy_language(const char* raw) {
    std::string language = raw != nullptr ? raw : "";
    const size_t dash = language.find('-');
    for (size_t i = 0; i < language.size(); i++) {
        const unsigned char c = static_cast<unsigned char>(language[i]);
        language[i] = static_cast<char>(
            dash != std::string::npos && i > dash ? std::toupper(c) : std::tolower(c));
    }
    return language;
}

/* "English (America)" -> "English, America": a parenthesis in a name would
 * read as the language in a saved voice's text. */
std::string tidy_name(const char* raw) {
    std::string name;
    for (const char* c = raw; c != nullptr && *c != '\0'; c++) {
        if (*c == '(') {
            while (!name.empty() && name.back() == ' ') {
                name.pop_back();
            }
            name += ", ";
        } else if (*c != ')') {
            name += *c;
        }
    }
    for (char& c : name) {
        if (c == '_') {
            c = ' ';
        }
    }
    return name;
}

int words_a_minute(float rate) {
    rate = std::clamp(std::isfinite(rate) ? rate : 0.5f, 0.0f, 1.0f);
    const float wpm = rate < 0.5f ?
                          kSlowestRate + (kNormalRate - kSlowestRate) * (rate / 0.5f) :
                          kNormalRate + (kFastestRate - kNormalRate) * ((rate - 0.5f) / 0.5f);
    return static_cast<int>(std::lround(wpm));
}

class EspeakVoiceBridge final : public VoiceBridge {
public:
    ~EspeakVoiceBridge() override { close(); }

    /* The bridge's word is an error string, and the worker that calls it is
     * a std::thread with no handler of its own, so nothing may throw out of
     * open or render: a throw would end the game instead of leaving the
     * voices unavailable. */
    std::string open(int count) override {
        try {
            return open_espeak(count);
        } catch (...) {
            return "eSpeak NG did not start";
        }
    }

    void close() override {
        if (m_open) {
            espeak_Terminate();
            m_open = false;
        }
        m_instances.clear();
    }

    std::vector<VoiceInfo> voices() override {
        std::vector<VoiceInfo> found;
        found.reserve(m_voices.size());
        for (const EspeakVoice& voice : m_voices) {
            found.push_back(voice.info);
        }
        return found;
    }

    /* American English where installed, else espeak's first voice. */
    int default_voice() override {
        for (size_t i = 0; i < m_voices.size(); i++) {
            if (m_voices[i].info.language == "en-US" &&
                m_voices[i].spec.find('+') == std::string::npos)
            {
                return static_cast<int>(i);
            }
        }
        return m_voices.empty() ? -1 : 0;
    }

    std::string set_voice(int which, int index) override {
        Instance* instance = find(which);
        if (instance == nullptr || index < 0 || index >= static_cast<int>(m_voices.size())) {
            return "no such voice";
        }
        instance->voice = index;
        return {};
    }

    std::string set_rate(int which, float rate) override {
        Instance* instance = find(which);
        if (instance == nullptr) {
            return "no such instance";
        }
        instance->rate = words_a_minute(rate);
        return {};
    }

    std::string render(int which, std::string_view utf8, RenderedLine& out) override {
        try {
            return render_line(which, utf8, out);
        } catch (...) {
            return "eSpeak NG could not speak";
        }
    }

    void turn() override {}

private:
    std::string open_espeak(int count) {
        const int sample_rate =
            espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, nullptr, espeakINITIALIZE_DONT_EXIT);
        if (sample_rate <= 0) {
            return "eSpeak NG did not start";
        }
        m_open = true;
        m_sample_rate = sample_rate;
        espeak_SetSynthCallback(collect);
        list_voices();
        if (m_voices.empty()) {
            close();
            return "eSpeak NG has no voices";
        }
        m_instances.assign(
            static_cast<size_t>(std::max(count, 0)), Instance{default_voice(), kNormalRate});
        m_applied = Instance{};
        return {};
    }

    std::string render_line(int which, std::string_view utf8, RenderedLine& out) {
        Instance* instance = find(which);
        if (instance == nullptr || !m_open) {
            return "no such instance";
        }
        if (instance->voice < 0 || instance->voice >= static_cast<int>(m_voices.size())) {
            return "no such voice";
        }
        if (instance->voice != m_applied.voice) {
            const std::string& spec = m_voices[static_cast<size_t>(instance->voice)].spec;
            if (espeak_SetVoiceByName(spec.c_str()) != EE_OK) {
                return "eSpeak NG could not set voice " + spec;
            }
            m_applied.voice = instance->voice;
            m_applied.rate = -1; /* a new voice resets the rate */
        }
        if (instance->rate != m_applied.rate &&
            espeak_SetParameter(espeakRATE, instance->rate, 0) == EE_OK)
        {
            m_applied.rate = instance->rate;
        }
        out = RenderedLine{};
        out.channels = 1;
        out.rate = m_sample_rate;
        const std::string text(utf8);
        const espeak_ERROR error = espeak_Synth(
            text.c_str(), text.size() + 1, 0, POS_CHARACTER, 0, espeakCHARS_UTF8, nullptr, &out);
        if (error != EE_OK) {
            return "eSpeak NG could not speak";
        }
        espeak_Synchronize();
        trim(out.samples);
        return {};
    }

    /* Called from inside eSpeak's C code during a render, so nothing may
     * throw out of it either: an exception unwinding through those frames
     * is undefined. A grow that fails stops this line instead. */
    static int collect(short* wav, int count, espeak_EVENT* events) noexcept {
        if (wav == nullptr || count <= 0 || events == nullptr || events->user_data == nullptr) {
            return 0;
        }
        try {
            RenderedLine& out = *static_cast<RenderedLine*>(events->user_data);
            out.samples.reserve(out.samples.size() + static_cast<size_t>(count));
            for (int i = 0; i < count; i++) {
                out.samples.push_back(static_cast<float>(wav[i]) / 32768.0f);
            }
        } catch (...) {
            return 1;
        }
        return 0;
    }

    static void trim(std::vector<float>& samples) {
        const auto loud = [](float s) { return std::fabs(s) >= kTrimLevel; };
        const auto first = std::find_if(samples.begin(), samples.end(), loud);
        if (first == samples.end()) {
            samples.clear();
            return;
        }
        const auto last = std::find_if(samples.rbegin(), samples.rend(), loud).base();
        samples = std::vector<float>(first, last);
    }

    void list_voices() {
        m_voices.clear();
        const espeak_VOICE** list = espeak_ListVoices(nullptr);
        for (; list != nullptr && *list != nullptr; list++) {
            const espeak_VOICE* voice = *list;
            if (voice->name == nullptr || voice->identifier == nullptr ||
                std::strncmp(voice->identifier, "mb/", 3) == 0)
            {
                continue; /* MBROLA voices need databases rarely installed */
            }
            /* languages: a priority byte, then the language, per entry. */
            const char* language = voice->languages != nullptr ? voice->languages + 1 : "";
            EspeakVoice entry;
            entry.info.name = tidy_name(voice->name);
            entry.info.language = tidy_language(language);
            entry.spec = voice->name;
            const bool english = entry.info.language.rfind("en", 0) == 0;
            m_voices.push_back(entry);
            if (english) {
                entry.info.name += " female";
                entry.spec += kFemaleVariant;
                m_voices.push_back(std::move(entry));
            }
        }
    }

    Instance* find(int which) {
        if (which < 0 || which >= static_cast<int>(m_instances.size())) {
            return nullptr;
        }
        return &m_instances[static_cast<size_t>(which)];
    }

    bool m_open = false;
    int m_sample_rate = 0;
    std::vector<EspeakVoice> m_voices;
    std::vector<Instance> m_instances;
    Instance m_applied;
};

/* Yours a female voice and the opponents' a male one, as on Windows. */
constexpr VoiceBackend kEspeakBackend{
    "eSpeak NG", {{{"English, America female", "en-US"}, {"English, America", "en-US"}}}};

}  // namespace

std::unique_ptr<VoiceBridge> make_espeak_voice_bridge() {
    return std::make_unique<EspeakVoiceBridge>();
}

const VoiceBackend& espeak_voice_backend() {
    return kEspeakBackend;
}

}  // namespace a11y
