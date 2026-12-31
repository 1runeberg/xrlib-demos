/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#include <catch2/catch_test_macros.hpp>
#include <demo-04_handtrackingxr/src/joint_indicators.hpp>

namespace app
{
	TEST_CASE( "Each hand updates its own joint poses and radii", "[handtrackingxr][joints]" )
	{
		std::vector< xrlib::SInstanceState > instances( XR_HAND_JOINT_COUNT_EXT * 2, xrlib::SInstanceState { XrVector3f { .x = 1.f, .y = 1.f, .z = 1.f } } );
		std::array< XrHandJointLocationEXT, XR_HAND_JOINT_COUNT_EXT > joints {};
		constexpr auto joint = XR_HAND_JOINT_LITTLE_TIP_EXT;
		constexpr auto right = XR_HAND_JOINT_COUNT_EXT + joint;

		joints[ joint ] = {
			.locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT,
			.pose = { .orientation = { .y = 1.f }, .position = { .x = -.3f, .y = 1.f, .z = -.5f } },
			.radius = .01f
		};
		UpdateJointIndicators( instances, XR_HAND_LEFT_EXT, joints );

		joints[ joint ].pose.position.x = .3f;
		joints[ joint ].radius = .02f;
		UpdateJointIndicators( instances, XR_HAND_RIGHT_EXT, joints );

		CHECK( instances[ joint ].pose.position.x == -.3f );
		CHECK( instances[ joint ].pose.orientation.y == 1.f );
		CHECK( instances[ joint ].scale.x == .01f );
		CHECK( instances[ right ].pose.position.x == .3f );
		CHECK( instances[ right ].scale.y == .02f );
		CHECK( instances[ right ].scale.z == .02f );
		CHECK( instances.front().scale.x == 1.f );
	}

	TEST_CASE( "A joint keeps its last pose until orientation tracking resumes", "[handtrackingxr][joints]" )
	{
		std::vector< xrlib::SInstanceState > instances( XR_HAND_JOINT_COUNT_EXT * 2, xrlib::SInstanceState { XrVector3f { .x = 1.f, .y = 1.f, .z = 1.f } } );
		std::array< XrHandJointLocationEXT, XR_HAND_JOINT_COUNT_EXT > joints {};
		auto &palm = joints[ XR_HAND_JOINT_PALM_EXT ];
		palm.locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
		palm.pose.position.z = -.4f;
		palm.radius = .03f;
		UpdateJointIndicators( instances, XR_HAND_LEFT_EXT, joints );

		// We still have a position but no valid orientation for this joint
		palm.locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT;
		palm.pose.position.z = -.6f;
		palm.radius = .04f;
		UpdateJointIndicators( instances, XR_HAND_LEFT_EXT, joints );
		CHECK( instances.front().pose.position.z == -.4f );
		CHECK( instances.front().scale.x == .03f );

		palm.locationFlags |= XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
		UpdateJointIndicators( instances, XR_HAND_LEFT_EXT, joints );
		CHECK( instances.front().pose.position.z == -.6f );
		CHECK( instances.front().scale.x == .04f );
	}
} // namespace app
