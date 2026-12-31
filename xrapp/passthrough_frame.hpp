/*
 * Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#pragma once

#include <algorithm>
#include <xrvk/renderables.hpp>

namespace xrapp
{
	inline void SetOpaqueFrame( xrlib::CRenderInfo::SFrameState &state )
	{
		state.compositionLayerFlags = 0;
		state.clearValues[ 0 ].color = { .float32 = { 0.f, 0.f, 0.f, 1.f } };
	}

#ifndef EXCLUDE_FB_PASSTHROUGH
	inline void SetPassthroughFrame( xrlib::CRenderInfo::SFrameState &state, auto *pPassthrough )
	{
		auto &layers = state.preAppFrameLayers;
		const auto IsPassthrough = []( const XrCompositionLayerBaseHeader *pLayer ) { return pLayer && pLayer->type == XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB; };

		if ( !pPassthrough || !pPassthrough->IsActive() )
		{
			std::erase_if( layers, IsPassthrough );
			return SetOpaqueFrame( state );
		}

		state.compositionLayerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT | XR_COMPOSITION_LAYER_CORRECT_CHROMATIC_ABERRATION_BIT | XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT;
		state.clearValues[ 0 ].color = { .float32 = { 0.f, 0.f, 0.f, 0.f } };

		// Add the passthrough layers before we render the scene
		if ( std::none_of( layers.begin(), layers.end(), IsPassthrough ) )
			pPassthrough->GetCompositionLayers( layers, false );
	}
#endif
} // namespace xrapp
