/*
 * Copyright 2024-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#include "app.hpp"

namespace app
{
	bool App::ScaleBlade( XrVector3f &outScale, float inputValue, float refreshRate, float scaleSpeed )
	{
		if ( refreshRate <= 0.0f )
			return false;

		// Set scale parameters
		constexpr float k_minScale = 0.005f;
		constexpr float k_maxScale = 0.04f;
		constexpr float k_deadzone = 0.4f;		// Center deadzone threshold
		constexpr float k_deadzoneRange = 0.1f; // Size of deadzone range

		// Ensure that we always go back to min scale
		if ( inputValue < 0.01f )
		{
			outScale.z = k_minScale;
			return false;
		}

		// Ensure that we always expand to max scale
		if ( inputValue > 0.9f )
		{
			outScale.z = k_maxScale;
			return true;
		}

		// Convert input value to a -1 to 1 range with deadzone
		float scaleFactor = 0.0f;
		if ( inputValue > k_deadzone + k_deadzoneRange )
		{

			// Map 0.5 to 1.0 range to 0 to 1
			scaleFactor = ( inputValue - ( k_deadzone + k_deadzoneRange ) ) / ( 1.0f - ( k_deadzone + k_deadzoneRange ) );
		}
		else if ( inputValue < k_deadzone - k_deadzoneRange )
		{

			// Map 0.0 to 0.3 range to -1 to 0
			scaleFactor = -1.0f * ( 1.0f - ( inputValue / ( k_deadzone - k_deadzoneRange ) ) );
		}

		// Calculate scale change based on input value
		float fps = 1000.0f / refreshRate;
		float scaleChange = scaleSpeed * fps * scaleFactor;

		// Set scale
		float newScale = outScale.z + scaleChange;

		// Set scale min max limits
		if ( newScale < k_minScale )
			newScale = k_minScale;
		else if ( newScale > k_maxScale )
			newScale = k_maxScale;

		// Update scale
		outScale.z = newScale;

		return true;
	}

	void App::SGameState::CycleRenderMode()
	{
		switch ( currentRenderMode )
		{
			case ERenderMode::Unlit:
				currentRenderMode = ERenderMode::BlinnPhong;
				return;
			case ERenderMode::BlinnPhong:
				currentRenderMode = ERenderMode::PBR;
				currentToneMapper = ETonemapOperator::None;
				return;
			case ERenderMode::PBR:
				break;
			default:
				currentRenderMode = ERenderMode::Unlit;
				return;
		}

		// Cycle through the tone mappers for PBR before switching back to unlit
		switch ( currentToneMapper )
		{
			case ETonemapOperator::None:
				currentToneMapper = ETonemapOperator::Reinhard;
				break;
			case ETonemapOperator::Reinhard:
				currentToneMapper = ETonemapOperator::ACES;
				break;
			case ETonemapOperator::ACES:
				currentToneMapper = ETonemapOperator::KHRNeutral;
				break;
			case ETonemapOperator::KHRNeutral:
				currentToneMapper = ETonemapOperator::Uncharted2;
				break;
			case ETonemapOperator::Uncharted2:
				currentToneMapper = ETonemapOperator::None;
				currentRenderMode = ERenderMode::Unlit;
				break;
			default:
				break;
		}
	}
} // namespace app
