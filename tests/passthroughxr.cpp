/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#include <catch2/catch_test_macros.hpp>
#include <passthrough_frame.hpp>

namespace xrapp
{
	namespace
	{
		struct SPassthrough
		{
			bool bActive = true;
			XrCompositionLayerBaseHeader layer { .type = XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB };

			bool IsActive() const { return bActive; }

			void GetCompositionLayers( std::vector< XrCompositionLayerBaseHeader * > &outLayers, bool bReset )
			{
				if ( bReset )
					outLayers.clear();

				outLayers.push_back( &layer );
			}
		};
	} // namespace

	TEST_CASE( "Passthrough adds its layer once and clears the scene to transparent", "[passthroughxr][layers]" )
	{
		xrlib::CRenderInfo::SFrameState state;
		SPassthrough passthrough;
		SetPassthroughFrame( state, &passthrough );
		SetPassthroughFrame( state, &passthrough );

		REQUIRE( state.preAppFrameLayers.size() == 1 );
		CHECK( state.preAppFrameLayers.front() == &passthrough.layer );
		CHECK( state.clearValues.front().color.float32[ 3 ] == 0.f );
		CHECK( state.compositionLayerFlags == ( XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT | XR_COMPOSITION_LAYER_CORRECT_CHROMATIC_ABERRATION_BIT | XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT ) );
	}

	TEST_CASE( "Stopping passthrough restores opaque rendering", "[passthroughxr][layers]" )
	{
		xrlib::CRenderInfo::SFrameState state;
		SPassthrough passthrough;
		SetPassthroughFrame( state, &passthrough );

		REQUIRE( state.preAppFrameLayers.size() == 1 );
		passthrough.bActive = false;
		SetPassthroughFrame( state, &passthrough );

		CHECK( state.preAppFrameLayers.empty() );
		CHECK( state.compositionLayerFlags == 0 );
		CHECK( state.clearValues.front().color.float32[ 3 ] == 1.f );
	}

	TEST_CASE( "Toggling passthrough keeps other composition layers", "[passthroughxr][layers]" )
	{
		xrlib::CRenderInfo::SFrameState state;
		XrCompositionLayerBaseHeader quad { .type = XR_TYPE_COMPOSITION_LAYER_QUAD };
		state.preAppFrameLayers.push_back( &quad );

		SPassthrough passthrough;
		SetPassthroughFrame( state, &passthrough );
		REQUIRE( state.preAppFrameLayers.size() == 2 );
		CHECK( state.preAppFrameLayers.back() == &passthrough.layer );

		passthrough.bActive = false;
		SetPassthroughFrame( state, &passthrough );
		REQUIRE( state.preAppFrameLayers.size() == 1 );
		CHECK( state.preAppFrameLayers.front() == &quad );

		passthrough.bActive = true;
		SetPassthroughFrame( state, &passthrough );
		REQUIRE( state.preAppFrameLayers.size() == 2 );
		CHECK( state.preAppFrameLayers.back() == &passthrough.layer );
	}
} // namespace xrapp
