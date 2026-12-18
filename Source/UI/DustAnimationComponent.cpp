#include "DustAnimationComponent.h"
#if JUCE_MAC
 #include <objc/message.h>
 #include <objc/runtime.h>
#endif

namespace granular::ui
{
bool systemReducesMotion()
{
   #if JUCE_MAC
    const auto workspaceClass = objc_getClass ("NSWorkspace");
    if (workspaceClass == nullptr)
        return false;
    const auto workspace = reinterpret_cast<id (*) (Class, SEL)> (objc_msgSend)
        (workspaceClass, sel_registerName ("sharedWorkspace"));
    const auto query = sel_registerName ("accessibilityDisplayShouldReduceMotion");
    if (class_respondsToSelector (object_getClass (workspace), query))
        return reinterpret_cast<BOOL (*) (id, SEL)> (objc_msgSend) (workspace, query) != 0;
   #endif
    return false;
}

void DustAnimationComponent::tick (bool enabled, float activity)
{
    if (! enabled)
    {
        if (energy > 0 || spawn > 0
            || std::any_of (particles.begin(), particles.end(), [] (const Particle& p) { return p.life > 0; }))
        {
            particles = {};
            energy = spawn = 0;
            repaint();
        }
        return;
    }

    const auto wasActive = energy > 0;
    const auto starting = ! wasActive && activity > 0;
    energy = juce::jmax (0.0f, juce::jmax (activity, energy - 0.05f));
    spawn += starting ? 4.0f : energy * 0.85f;
    while (spawn >= 1.0f)
    {
        spawn -= 1.0f;
        for (auto& p : particles)
            if (p.life <= 0)
            {
                p = { random.nextFloat() * static_cast<float> (getWidth()), 1,
                      1.15f + random.nextFloat() * 0.95f, 1, 1.25f + random.nextFloat() * 1.65f };
                break;
            }
    }

    auto animated = wasActive;
    for (auto& p : particles)
        if (p.life > 0)
        {
            p.life -= 0.034f;
            p.x += p.speed * 0.32f;
            p.y += p.speed;
            animated = true;
        }
    if (animated)
        repaint();
}

void DustAnimationComponent::paint (juce::Graphics& g)
{
    for (const auto& p : particles)
        if (p.life > 0)
        {
            g.setColour (sand.withAlpha (p.life * 0.60f));
            g.fillEllipse (p.x, p.y, p.size, p.size);
        }
}
}
