#pragma once
#include "LookAndFeel.h"

namespace granular::ui
{
bool systemReducesMotion();

class DustAnimationComponent final : public juce::Component
{
public:
    DustAnimationComponent() { setInterceptsMouseClicks (false, false); }
    void tick (bool enabled, float activity);
    void paint (juce::Graphics&) override;

private:
    struct Particle { float x = 0, y = 0, speed = 0, life = 0, size = 0; };
    std::array<Particle, 32> particles {};
    juce::Random random;
    float energy = 0, spawn = 0;
};
}
