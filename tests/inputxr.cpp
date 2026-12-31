/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <demo-05_inputxr/src/app.hpp>

namespace app
{
	TEST_CASE( "Releasing or fully squeezing the trigger resets the blade length", "[inputxr][blade]" )
	{
		XrVector3f scale { .x = .1f, .y = .2f, .z = .02f };

		CHECK_FALSE( App::ScaleBlade( scale, 1.f, 0.f ) );
		CHECK( scale.z == .02f );

		CHECK( App::ScaleBlade( scale, 1.f, 90.f ) );
		CHECK( scale.z == .04f );

		CHECK_FALSE( App::ScaleBlade( scale, 0.f, 90.f ) );
		CHECK( scale.z == .005f );
		CHECK( scale.x == .1f );
		CHECK( scale.y == .2f );
	}

	TEST_CASE( "Blade length holds in the deadzone and scales with elapsed time", "[inputxr][blade]" )
	{
		XrVector3f scale { .x = 1.f, .y = 1.f, .z = .02f };
		App::ScaleBlade( scale, .4f, 60.f );
		CHECK( scale.z == .02f );

		// Two frames at 120 Hz should give us the same blade length as one at 60 Hz
		auto fast = scale;
		App::ScaleBlade( scale, .75f, 60.f );
		App::ScaleBlade( fast, .75f, 120.f );
		App::ScaleBlade( fast, .75f, 120.f );

		CHECK( scale.z > .02f );
		CHECK_THAT( fast.z, Catch::Matchers::WithinAbs( scale.z, 1e-6f ) );

		App::ScaleBlade( scale, .75f, 60.f, 1.f );
		CHECK( scale.z == .04f );

		App::ScaleBlade( scale, .15f, 60.f, 1.f );
		CHECK( scale.z == .005f );
	}

	TEST_CASE( "Render mode cycles through the PBR tone mappers before returning to unlit", "[inputxr][lighting]" )
	{
		App::SGameState state;
		REQUIRE( state.currentRenderMode == ERenderMode::Unlit );

		state.CycleRenderMode();
		CHECK( state.currentRenderMode == ERenderMode::BlinnPhong );

		for ( const auto toneMapper : { ETonemapOperator::None, ETonemapOperator::Reinhard, ETonemapOperator::ACES, ETonemapOperator::KHRNeutral, ETonemapOperator::Uncharted2 } )
		{
			state.CycleRenderMode();
			CHECK( state.currentRenderMode == ERenderMode::PBR );
			CHECK( state.currentToneMapper == toneMapper );
		}

		state.CycleRenderMode();
		CHECK( state.currentRenderMode == ERenderMode::Unlit );
		CHECK( state.currentToneMapper == ETonemapOperator::None );
	}
} // namespace app
