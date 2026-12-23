/* TRAUNWERK for MPC OS: what the original processor needs of juce_audio_processors, without a window system.
 * JUCE's own headless module gives AudioProcessor and the parameter classes. AudioProcessorValueTreeState lives in JUCE's
 * GUI module, so the part of it the original uses is written again here, with the same saved format ("PARAMS" / "PARAM" id,
 * value), so projects and states of the desktop plug-in and of this port are interchangeable.
 * Part of TRAUNWERK for MPC OS (L'Cronx), AGPL-3.0. */
#pragma once
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_data_structures/juce_data_structures.h>
#include <map>
#include <functional>

namespace juce
{
class AudioProcessorEditor {};   // never made here: the port draws its own pages

class AudioProcessorValueTreeState
{
public:
    struct ParameterLayout
    {
        std::vector<std::unique_ptr<AudioProcessorParameterGroup>> groups;
        std::vector<std::unique_ptr<RangedAudioParameter>> params;
        std::vector<int> order;    // 0 group, 1 parameter
        void add (std::unique_ptr<AudioProcessorParameterGroup> g) { groups.push_back (std::move (g)); order.push_back (0); }
        template <typename P> void add (std::unique_ptr<P> p) { params.push_back (std::move (p)); order.push_back (1); }
    };

    AudioProcessorValueTreeState (AudioProcessor& p, UndoManager*, const Identifier& type, ParameterLayout layout)
        : state (type)
    {
        size_t gi = 0, pi = 0;
        for (int o : layout.order)
        {
            if (o == 0)
            {
                auto g = std::move (layout.groups[gi++]);
                for (auto* q : g->getParameters (true)) attach (dynamic_cast<RangedAudioParameter*> (q));
                p.addParameterGroup (std::move (g));
            }
            else
            {
                auto* q = layout.params[pi].release(); ++pi;
                attach (q);
                p.addParameter (q);
            }
        }
    }

    std::atomic<float>* getRawParameterValue (StringRef id) const
    {
        auto it = map.find (String (id));
        return it == map.end() ? nullptr : &it->second->raw;
    }
    RangedAudioParameter* getParameter (StringRef id) const
    {
        auto it = map.find (String (id));
        return it == map.end() ? nullptr : it->second->param;
    }

    ValueTree copyState()
    {
        ValueTree t (state.getType());
        for (auto& a : list)
        {
            ValueTree c ("PARAM");
            c.setProperty ("id", a->id, nullptr);
            c.setProperty ("value", a->raw.load(), nullptr);
            t.addChild (c, -1, nullptr);
        }
        return t;
    }
    void replaceState (const ValueTree& t)
    {
        for (auto& a : list)
        {
            const auto c = t.getChildWithProperty ("id", a->id);
            const float norm = c.isValid() && c.hasProperty ("value") ? a->param->convertTo0to1 ((float) c["value"])
                                                                      : a->param->getDefaultValue();
            a->param->setValueNotifyingHost (norm);
        }
    }

    ValueTree state;

    /** the port hears about every change: index in the parameter list */
    std::function<void (int)> onChange;
    int size() const                                { return (int) list.size(); }
    RangedAudioParameter* at (int i) const          { return list[(size_t) i]->param; }
    const String& idAt (int i) const                { return list[(size_t) i]->id; }
    float valueAt (int i) const                     { return list[(size_t) i]->raw.load(); }

private:
    struct Slot : AudioProcessorParameter::Listener
    {
        Slot (AudioProcessorValueTreeState& o, RangedAudioParameter* p, int i) : owner (o), param (p), id (p->paramID), index (i)
        {
            raw.store (p->convertFrom0to1 (p->getValue()));
            p->addListener (this);
        }
        void parameterValueChanged (int, float v) override
        {
            raw.store (param->convertFrom0to1 (v));
            if (owner.onChange) owner.onChange (index);
        }
        void parameterGestureChanged (int, bool) override {}
        AudioProcessorValueTreeState& owner;
        RangedAudioParameter* param;
        String id;
        int index;
        std::atomic<float> raw { 0.0f };
    };
    void attach (RangedAudioParameter* p)
    {
        list.push_back (std::make_unique<Slot> (*this, p, (int) list.size()));
        map[p->paramID] = list.back().get();
    }
    std::vector<std::unique_ptr<Slot>> list;
    std::map<String, Slot*> map;
};
}
