// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio on this machine's sound card, as the application plays it, and the callbacks that glitch (not a test:
// it plays through the default output and opens the window). Three phases of a few seconds each: the room alone, the
// window drawn at its display's rate, the window drawn while fields are struck softly, then while the head turns. For each: the callbacks late or
// skipped (app/audio/studio_audio.hpp), the device's own count when it keeps one, the largest share of a callback.
// An argument sets the threads (the application's choice otherwise).
#include <algorithm>
#include <chrono>
#include <functional>
#include <memory>
#include <thread>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_window.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "constants/handpan/scales.hpp"

namespace
{
constexpr int PHASE_MS = 8000;
constexpr int STRIKE_EVERY_MS = 300;
constexpr int SOFT_VELOCITY = 30;
constexpr int SLICE_MS = 10;
constexpr double TURN_DEGREES_PER_SECOND = 180.0; // a quick drag of the head

// what a phase does while it listens
enum class Gesture
{
    none,
    strike,
    turn
};

using Clock = std::chrono::steady_clock;

// runs `action` on the message thread and waits for it
void on_message_thread(const std::function<void()>& action)
{
    juce::WaitableEvent done;
    juce::MessageManager::callAsync([&] {
        action();
        done.signal();
    });
    done.wait();
}

// one phase, from the driving thread: its xruns and the largest share of a callback
void phase(const char* name, grms::ui::StudioAudio& audio, Gesture gesture)
{
    const std::uint64_t before = audio.xruns();
    int device_before = 0;
    on_message_thread([&] { device_before = audio.device_xruns(); });
    audio.load();
    float worst = 0.0f;
    std::size_t field = 0;
    const Clock::time_point start = Clock::now();
    for (int slice = 0; Clock::now() - start < std::chrono::milliseconds(PHASE_MS); ++slice)
    {
        if (gesture == Gesture::turn)
            juce::MessageManager::callAsync([&audio] {
                grms::Pose listener = audio.session()->setup().project.listener;
                listener.yaw += TURN_DEGREES_PER_SECOND * SLICE_MS / 1000.0;
                audio.session()->move_listener(listener);
            });
        if (gesture == Gesture::strike && slice % (STRIKE_EVERY_MS / SLICE_MS) == 0)
        {
            const int note = grms::handpan::D_KURD[field];
            juce::MessageManager::callAsync([&audio, note] { audio.play(0, note, SOFT_VELOCITY); });
            field = (field + 1) % grms::handpan::D_KURD.size();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(SLICE_MS));
        worst = std::max(worst, audio.load());
    }
    int device_after = 0;
    on_message_thread([&] { device_after = audio.device_xruns(); });
    std::printf("%-34s xruns %4llu   device %s   worst callback %5.1f %%\n", name,
                static_cast<unsigned long long>(audio.xruns() - before),
                device_after < 0 ? "  -" : juce::String(device_after - device_before).paddedLeft(' ', 3).toRawUTF8(),
                100.0 * worst);
    std::fflush(stdout);
}
} // namespace

int main(int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI juce;
    grms::ui::StudioLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel(&look);
    int result = 0;
    {
        grms::StudioSetup setup = grms::ui::StudioApplication::first_setup();
        if (argc > 1)
            setup.threads = static_cast<std::size_t>(std::max(1, std::atoi(argv[1])));
        grms::ui::StudioAudio audio(setup);
        std::unique_ptr<grms::ui::StudioWindow> window;
        std::thread driver;
        audio.on_session = [&] {
            juce::AudioIODevice* device = audio.devices().getCurrentAudioDevice();
            if (audio.session() == nullptr || device == nullptr || driver.joinable())
            {
                if (audio.session() == nullptr)
                {
                    std::printf("no session: %s\n", audio.status().toRawUTF8());
                    result = 1;
                    juce::MessageManager::getInstance()->stopDispatchLoop();
                }
                return;
            }
            audio.session()->wait_idle();
            std::printf("%s (%s), %.1f kHz, %d samples (%.2f ms), %zu threads\n", device->getName().toRawUTF8(),
                        device->getTypeName().toRawUTF8(), device->getCurrentSampleRate() / 1000.0,
                        device->getCurrentBufferSizeSamples(),
                        1000.0 * device->getCurrentBufferSizeSamples() / device->getCurrentSampleRate(),
                        setup.threads);
            driver = std::thread([&] {
                phase("the room alone", audio, Gesture::none);
                on_message_thread([&] {
                    window = std::make_unique<grms::ui::StudioWindow>(audio, juce::String());
                    window->view().refresh();
                });
                phase("the window drawn", audio, Gesture::none);
                phase("the window drawn, fields struck", audio, Gesture::strike);
                phase("the window drawn, the head turning", audio, Gesture::turn);
                juce::MessageManager::callAsync([&] {
                    window.reset();
                    juce::MessageManager::getInstance()->stopDispatchLoop();
                });
            });
        };
        juce::MessageManager::getInstance()->runDispatchLoop();
        if (driver.joinable())
            driver.join();
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return result;
}
