// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/style/assets.hpp"

#include <cstring>

#include <ui_assets.h>

namespace grms::ui
{
std::unique_ptr<juce::XmlElement> Assets::svg(const char* file)
{
    for (int i = 0; i < grms_assets::namedResourceListSize; ++i)
    {
        const char* resource = grms_assets::namedResourceList[i];
        if (std::strcmp(grms_assets::getNamedResourceOriginalFilename(resource), file) != 0)
            continue;
        int size = 0;
        const char* data = grms_assets::getNamedResource(resource, size);
        return juce::parseXML(juce::String::fromUTF8(data, size));
    }
    return nullptr;
}
} // namespace grms::ui
