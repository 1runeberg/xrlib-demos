/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <demo-06_gltfxr/src/aim_ray.hpp>
#include <demo-06_gltfxr/src/frame_stats.hpp>
#include <demo-06_gltfxr/src/models.hpp>
#include <limits>
#include <numbers>

TEST_CASE( "GLTFXR waits for a horizontal heading and keeps the first valid placement", "[gltfxr][scene]" )
{
	SSceneState scene;
	constexpr float half = std::numbers::sqrt2_v< float > * .5f;
	constexpr XrVector3f position { .x = 1.f, .y = 1.7f, .z = 2.f };

	CHECK_FALSE( scene.Place( { .orientation = { .x = half, .w = half }, .position = position } ) );
	CHECK_FALSE( scene.placed );

	REQUIRE( scene.Place( { .orientation = { .y = half, .w = half }, .position = position } ) );
	CHECK_THAT( scene.position.x, Catch::Matchers::WithinAbs( position.x - SSceneState::distance, 1e-5f ) );
	CHECK( scene.position.y == position.y );
	CHECK_THAT( scene.position.z, Catch::Matchers::WithinAbs( position.z, 1e-5f ) );

	const auto anchor = scene.PanelPosition( SPanelLayout::offset );
	CHECK( scene.Place( { .orientation = { .w = 1.f }, .position = {} } ) );
	CHECK( scene.PanelPosition( SPanelLayout::offset ).z == anchor.z );
}

TEST_CASE( "Floor corrections leave the model at head height and ignore invalid locations", "[gltfxr][scene]" )
{
	SSceneState scene;
	XrSpaceLocation floor { .type = XR_TYPE_SPACE_LOCATION, .locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT };
	CHECK_FALSE( scene.UpdateFloor( floor ) );

	REQUIRE( scene.Place( { .orientation = { .w = 1.f }, .position = { .y = 1.7f } } ) );
	CHECK( scene.UpdateFloor( floor ) );
	CHECK( scene.position.y == 1.7f );

	for ( const float height : { 2.f, std::numeric_limits< float >::quiet_NaN() } )
	{
		floor.pose.position.y = height;
		CHECK_FALSE( scene.UpdateFloor( floor ) );
	}

	floor.locationFlags = 0;
	floor.pose.position.y = -.5f;
	CHECK_FALSE( scene.UpdateFloor( floor ) );
	CHECK( scene.floorY == 0.f );
}

TEST_CASE( "The controller ray stops at the selected model panel and misses beyond its edge", "[gltfxr][panels]" )
{
	SSceneState scene;
	REQUIRE( scene.Place( { .orientation = { .w = 1.f }, .position = { .y = 1.6f } } ) );

	// (1) Aim at the first row on the left panel
	constexpr int side = -1;
	const auto panel = SPanelLayout::Pose( scene, side );
	const auto Ray = [ & ]( float x )
	{
		const auto offset = SSceneState::Rotate( panel.orientation, { .x = x, .y = SPanelLayout::listTop - .5f * SPanelLayout::rowHeight, .z = .7f } );
		return XrPosef { .orientation = panel.orientation, .position = { .x = panel.position.x + offset.x, .y = panel.position.y + offset.y, .z = panel.position.z + offset.z } };
	};

	// (2) Check where the controller ray hits the panel
	const auto ray = Ray( -.2f );
	float x = 0, y = 0;
	REQUIRE( SPanelLayout::Intersect( scene, side, ray, x, y ) );
	CHECK_THAT( SAimRay::Length( scene, ray ), Catch::Matchers::WithinAbs( .7f, 1e-5f ) );

	// (3) Scroll down one row and check which model the same ray selects
	const auto models = DemoModels();
	SPanelScroll scroll;
	REQUIRE( scroll.Drag( 1.1f * SPanelLayout::rowHeight, SPanelLayout::rowHeight, models.size(), SPanelLayout::modelRows ) );
	const auto regions = SPanelLayout::Regions( scroll.first, models.size(), 0, 0, 0, 0, true, false, false );
	CHECK( SPanelLayout::Hit( regions, side, x, y ) == SPanelLayout::RowTarget( 1, false ) );
	CHECK_FALSE( SPanelLayout::Intersect( scene, side, Ray( -SPanelLayout::width ), x, y ) );
	CHECK( SPanelLayout::Regions( scroll.first, models.size(), 0, 0, 0, 0, true, false, true ).empty() );
}

TEST_CASE( "The aim ray needs a tracked controller away from head height", "[gltfxr][input]" )
{
	constexpr XrSpaceLocationFlags valid = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
	constexpr XrSpaceLocationFlags tracked = XR_SPACE_LOCATION_POSITION_TRACKED_BIT | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
	const XrSpaceLocation head { .type = XR_TYPE_SPACE_LOCATION, .locationFlags = valid };
	SAimRay::SSample sample { .flags = valid | tracked, .active = true, .controller = SAimRay::IsController( "/interaction_profiles/oculus/touch_controller" ) };

	CHECK_FALSE( SAimRay::Visible( sample, head, false ) );
	sample.pose.position.y = -.4f;
	CHECK( SAimRay::Visible( sample, head, false ) );
	CHECK_FALSE( SAimRay::Visible( sample, head, true ) );

	sample.flags = valid;
	CHECK_FALSE( SAimRay::Visible( sample, head, false ) );
}

TEST_CASE( "The frame graph counts a missed frame and treats a pause as a gap", "[gltfxr][frames]" )
{
	SFrameStats stats;
	stats.Add( 10, 10, 4, 6 );
	stats.Add( 10, 20, 12, 8 );
	stats.Add( 10, SFrameStats::gapMs + 1, 0, 0 );

	const auto summary = stats.Summary();
	CHECK( summary.frames == 2 );
	CHECK( summary.missed == 1 );
	CHECK( summary.intervalAverage == 15 );
	CHECK_FALSE( stats.At( 2 ).valid );
}
