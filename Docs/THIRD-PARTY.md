# FRACTURE licensing and dependencies

Copyright © 2026 FRACTURE contributors. Distributed without warranty.

| Scope | Terms |
| --- | --- |
| [Engine.h](../Source/Engine.h), [Engine.cpp](../Source/Engine.cpp) and [Texture.h](../Source/Texture.h), including the preset and parameter tables | [MIT](../LICENSES/MIT.txt). These three files use only the C++17 standard library. Keep the copyright and permission notice with copies or substantial portions. |
| Combined FRACTURE plugin, editor, JUCE integration, tests, scripts, documentation and other project files unless separately marked | [GNU Affero General Public License, version 3 only](../LICENSE) (AGPL-3.0-only). |
| Code adapted from [PALIMPSEST](https://github.com/mannigfalter-band/palimpsest-plugin) | Copyright © 2026 PALIMPSEST contributors. The plugin and editor scaffolding, host checks, player template and build setup were adapted for FRACTURE in December 2026 under AGPL-3.0-only. See the individual file headers. |
| [JUCE 8.0.18-security](https://github.com/juce-framework/JUCE/blob/e929d107f59a7d14d826236bbe66fcc4ee46fdc8/LICENSE.md) | Copyright © Raw Material Software Limited. This open-source plugin uses JUCE under AGPLv3. JUCE also offers separate commercial terms. |

The build downloads [JUCE at commit e929d107f59a7d14d826236bbe66fcc4ee46fdc8](https://github.com/juce-framework/JUCE/tree/e929d107f59a7d14d826236bbe66fcc4ee46fdc8) unless a local source directory is supplied. See [JUCE's dependency notices](https://github.com/juce-framework/JUCE/blob/e929d107f59a7d14d826236bbe66fcc4ee46fdc8/LICENSE.md#the-juce-framework-dependencies), including the [VST3 SDK](https://github.com/juce-framework/JUCE/blob/e929d107f59a7d14d826236bbe66fcc4ee46fdc8/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt) under MIT and the [AudioUnit SDK](https://github.com/juce-framework/JUCE/blob/e929d107f59a7d14d826236bbe66fcc4ee46fdc8/modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt) under Apache-2.0.

## Distribution

This repository publishes source. The build scripts produce local test bundles. Anyone distributing binaries under AGPLv3 should include the licence, applicable notices and access to the corresponding source for the exact build, including the required framework sources, changes and build scripts, following [section 6](../LICENSE).

The optional comparison with PALIMPSEST uses a separately obtained copy of its engine. Preserve its own MIT notice when redistributing that engine. No recordings, third-party manuals or hardware manufacturer demos are included. Product names identify technical references. FRACTURE is an independent MANNIGFALTER project.
