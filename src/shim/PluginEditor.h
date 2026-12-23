/* stands in for the original's window (upstream/Source/PluginEditor.*), which needs a desktop: the port draws its own pages */
#pragma once
#include "PluginProcessor.h"
struct TraunwerkEditor : juce::AudioProcessorEditor { explicit TraunwerkEditor (TraunwerkProcessor&) {} };
