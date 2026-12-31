/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#pragma once

#include <openxr/openxr.h>
#include <string>
#include <vector>

struct SModelEntry
{
	std::string name, file, textures;
	float scale = 1.f;
	XrQuaternionf orientation { .x = 0, .y = 0, .z = 0, .w = 1 }; // Display orientation, applied before measuring the model's height
};

inline std::vector< SModelEntry > DemoModels()
{
	return {
		{ .name = "Damaged Helmet", .file = "PreparedHelmet/DamagedHelmet.glb", .textures = "PreparedHelmet/textures" },
		{ .name = "Fox", .file = "PreparedFox/Fox.glb", .textures = "PreparedFox/textures", .scale = .8f },
		{ .name = "BrainStem", .file = "PreparedBrainStem/BrainStem.glb", .textures = "PreparedBrainStem/textures" },
		{ .name = "Flight Helmet", .file = "PreparedFlightHelmet/FlightHelmet.gltf", .textures = "PreparedFlightHelmet/textures" },

		// Palm towards the viewer with the fingers up
		{ .name = "SteamVR Glove", .file = "PreparedSteamVRGlove/steamvr_glove_l.glb", .textures = "PreparedSteamVRGlove/textures", .scale = .85f, .orientation = { .x = -.5f, .y = .5f, .z = .5f, .w = .5f } },
		{ .name = "Saber Hilt", .file = "PreparedSaber/Saber.gltf", .textures = "PreparedSaber/textures" } };
}
