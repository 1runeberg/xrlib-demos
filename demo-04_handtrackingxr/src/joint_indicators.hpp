/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#pragma once

#include <span>
#include <xrvk/renderables.hpp>

namespace app
{
	inline void UpdateJointIndicators( std::span< xrlib::SInstanceState > instances, XrHandEXT hand, std::span< const XrHandJointLocationEXT, XR_HAND_JOINT_COUNT_EXT > joints )
	{

		// Offset by XR_HAND_JOINT_COUNT_EXT to store right hand instances after left hand
		const size_t offset = hand == XR_HAND_RIGHT_EXT ? XR_HAND_JOINT_COUNT_EXT : 0;
		for ( size_t i = 0; i < joints.size(); ++i )
		{
			const auto &joint = joints[ i ];
			if ( !( joint.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT ) )
				continue;

			auto &indicator = instances[ offset + i ];
			indicator.pose = joint.pose;
			indicator.scale = { .x = joint.radius, .y = joint.radius, .z = joint.radius };
		}
	}
} // namespace app
