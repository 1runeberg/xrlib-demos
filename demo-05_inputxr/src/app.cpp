/*
 * Copyright 2024-26 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
 * Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
 * SPDX-License-Identifier: Apache-2.0
 */


#include <app.hpp>
#include <passthrough_frame.hpp>

namespace app
{

#ifdef XR_USE_PLATFORM_ANDROID

	App::App( struct android_app *pAndroidApp, const std::string &sAppName, const XrVersion32 unAppVersion, const ELogLevel eMinLogLevel )
		: XrApp( pAndroidApp, sAppName, unAppVersion, eMinLogLevel )
	{

	}
#else
	App::App( int argc, char *argv[], const std::string &sAppName, const XrVersion32 unAppVersion, const ELogLevel eMinLogLevel )
		: XrApp( argc, argv, sAppName, unAppVersion, eMinLogLevel )
	{

	}
#endif

	App::~App() 
	{ 
		ReleaseBackdrop();
	}

	void App::ReleaseBackdrop()
	{
		if ( !m_pXrSession || !m_pXrSession->GetVulkan() || !m_pXrSession->GetVulkan()->GetVkLogicalDevice() )
			return;

		// The sky texture and night lighting belong to the device, so release them while it's still alive
		vkDeviceWaitIdle( m_pXrSession->GetVulkan()->GetVkLogicalDevice() );
		if ( pRenderInfo && assets.pNightLighting )
			pRenderInfo->SetEnvironment( nullptr );

		assets.pNightLighting.reset();
		if ( pTextureManager && assets.skyTexture.image != VK_NULL_HANDLE )
			pTextureManager->DestroyTexture( assets.skyTexture );
	}

#ifdef XR_USE_PLATFORM_ANDROID
	void App::Init()
#else
	int App::Init() 
#endif
	{ 
		// (1) Define api layers and extensions our app needs
		std::vector< const char * > vecAPILayers;
		std::vector< const char * > vecRequiredExtensions = {
			XR_KHR_VULKAN_ENABLE_EXTENSION_NAME,
#ifndef EXCLUDE_KHR_VISIBILITY_MASK
			XR_KHR_VISIBILITY_MASK_EXTENSION_NAME,
#endif
			ValveFrame::k_pccExtensionName,
#ifndef EXCLUDE_FB_PASSTHROUGH
			XR_FB_PASSTHROUGH_EXTENSION_NAME,	  // Passthrough extension our app will use
			XR_FB_TRIANGLE_MESH_EXTENSION_NAME,	  // Optional, used to project to passthrough to a mesh, not shown in this demo
#endif
#ifndef EXCLUDE_FB_DISPLAY_REFRESH
			XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME, // Display refresh rate for consistent animations across devices
#endif
		};

		// (2) Initialize openxr instance
		if ( !XR_UNQUALIFIED_SUCCESS( InitInstance( vecRequiredExtensions, vecAPILayers ) ) )
            #ifdef XR_USE_PLATFORM_ANDROID
            return;
            #else
            return EXIT_FAILURE;
            #endif

		// (3) Initialize openxr session
		SSessionSettings defaultSessionSettings;
		if ( !XR_UNQUALIFIED_SUCCESS( InitSession( defaultSessionSettings ) ) )
            #ifdef XR_USE_PLATFORM_ANDROID
            return;
            #else
            return EXIT_FAILURE;
            #endif


#ifndef EXCLUDE_FB_PASSTHROUGH
		// (4) Initialize FB Passthrough
		if ( GetPassthrough() )
		{
			// (4.1) Initialize passthrough
			if ( !XR_UNQUALIFIED_SUCCESS( InitPassthrough() ) )
            #ifdef XR_USE_PLATFORM_ANDROID
                return;
            #else
                return EXIT_FAILURE;
            #endif

			// (4.2) Create passthrough layer
			if ( !XR_UNQUALIFIED_SUCCESS(
					 GetPassthrough()->AddLayer( GetSession()->GetXrSession(), ExtBase_Passthrough::ELayerType::FULLSCREEN, XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT, XR_PASSTHROUGH_IS_RUNNING_AT_CREATION_BIT_FB ) ) )
                    #ifdef XR_USE_PLATFORM_ANDROID
                    return;
                    #else
                    return EXIT_FAILURE;
                    #endif
		}
#endif

		// (5) Initialize renderer
		if ( !XR_UNQUALIFIED_SUCCESS( InitRender( { VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB }, { VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT } ) ) )
            #ifdef XR_USE_PLATFORM_ANDROID
            return;
            #else
            return EXIT_FAILURE;
            #endif

		// (6) Create render pass
		if ( !XR_UNQUALIFIED_SUCCESS( CreateMainRenderPass() ) )
            #ifdef XR_USE_PLATFORM_ANDROID
            return;
            #else
            return EXIT_FAILURE;
            #endif

		// (7) Create graphics pipelines
		CreateGraphicsPipelines();

		// (8) Create vis masks
		CreateVismasks();

        #ifndef XR_USE_PLATFORM_ANDROID
        return EXIT_SUCCESS;
        #endif
	}

	void App::CreateGraphicsPipelines()
	{
		// (1) Vismask
		if ( BUseVisVMask() )
			CreatePipeline_VisMask( defaultShaders.vismaskVertexShaders, defaultShaders.vismaskFragmentShaders );

		// (2) Pipeline for primitives
		pipelines.primitiveLayout = pRenderInfo->AddNewLayout();
		pipelines.primitives = pRenderInfo->AddNewPipeline();
		CreatePipeline_Primitives( pipelines.primitiveLayout, pipelines.primitives, defaultShaders.primitivesVertexShader, defaultShaders.primitivesFragmentShader );

		// (3) Main pipeline for pbr 
		m_pRender->CreateGraphicsPipeline_PBR(
        #ifdef XR_USE_PLATFORM_ANDROID
            m_pRender->GetAppInstance()->GetAssetManager(),
        #endif
			pipelines,
			pipelines.pbr,
			pRenderInfo.get(),
			25, // potential mesh count
			mainRenderPass,
			defaultShaders.meshPbrVertexShader,
			defaultShaders.meshPbrFragmentShader,
			true	// Create pbr and scene lighting layout and descriptors
		);

		// (4) Night grid backdrop pipelines

		// The opaque floor writes depth first, then the sky sits at the far plane so the depth test skips
		// every pixel the floor already covers
		SPipelineStateInfo backdropState = m_pRender->CreateDefaultPipelineState(
			m_pRender->GetTextureWidth(),
			m_pRender->GetTextureHeight() );
		backdropState.rasterization.cullMode = VK_CULL_MODE_NONE;

		m_pRender->CreateGraphicsPipeline_CustomPBR(
        #ifdef XR_USE_PLATFORM_ANDROID
                m_pRender->GetAppInstance()->GetAssetManager(),
        #endif
			pipelines,
			pipelines.floor,
			pRenderInfo.get(),
			mainRenderPass,
			"backdrop.vert.spv",
			"night_grid_floor.frag.spv",
			backdropState,
			false, // reuse main pbr pipeline layouts
			4	   // potential mesh count
		);

		backdropState.depthStencil.depthWriteEnable = VK_FALSE;
		backdropState.depthStencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

		m_pRender->CreateGraphicsPipeline_CustomPBR(
        #ifdef XR_USE_PLATFORM_ANDROID
                m_pRender->GetAppInstance()->GetAssetManager(),
        #endif
			pipelines,
			pipelines.sky,
			pRenderInfo.get(),
			mainRenderPass,
			"backdrop_far.vert.spv",
			"night_grid_sky.frag.spv",
			backdropState,
			false,
			4
		);

		// Stars and shooting stars add their glow over the sky, still behind anything that wrote depth
		auto &starBlend = backdropState.colorBlendAttachments.front();
		starBlend.blendEnable = VK_TRUE;
		starBlend.srcColorBlendFactor = starBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
		starBlend.colorBlendOp = VK_BLEND_OP_ADD;
		starBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		starBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		starBlend.alphaBlendOp = VK_BLEND_OP_ADD;

		m_pRender->CreateGraphicsPipeline_CustomPBR(
        #ifdef XR_USE_PLATFORM_ANDROID
                m_pRender->GetAppInstance()->GetAssetManager(),
        #endif
			pipelines,
			m_unStarsPipeline,
			pRenderInfo.get(),
			mainRenderPass,
			"night_grid_stars.vert.spv",
			"night_grid_stars.frag.spv",
			backdropState,
			false,
			4
		);

		// Alpha blending for the plasma blades and buttons
		SPipelineStateInfo pipelineInfo = m_pRender->CreateDefaultPipelineState( 
			m_pRender->GetTextureWidth(), 
			m_pRender->GetTextureHeight() );

		pipelineInfo.colorBlendAttachments.clear();
		VkPipelineColorBlendAttachmentState colorBlending = m_pRender->GenerateColorBlendAttachment( true );
		pipelineInfo.colorBlendAttachments.push_back( colorBlending );
		pipelineInfo.colorBlend = m_pRender->GeneratePipelineStateCI_ColorBlendCI( pipelineInfo.colorBlendAttachments );

		// (5) Plasma blade pipeline (based on PBR layout)
		
		m_pRender->CreateGraphicsPipeline_CustomPBR(
        #ifdef XR_USE_PLATFORM_ANDROID
                m_pRender->GetAppInstance()->GetAssetManager(),
        #endif
			pipelines,
			pipelines.bladePipeline,
			pRenderInfo.get(),
			mainRenderPass,
			defaultShaders.meshPbrVertexShader,
			"plasma_blade.frag.spv",
			pipelineInfo,
			false, // reuse main pbr pipeline layouts
			3	   // potential mesh count
		);

		// (6) Plasma blade button pipeline (based on PBR layout)
		m_pRender->CreateGraphicsPipeline_CustomPBR(
        #ifdef XR_USE_PLATFORM_ANDROID
                m_pRender->GetAppInstance()->GetAssetManager(),
        #endif
			pipelines,
			pipelines.buttonPipeline,
			pRenderInfo.get(),
			mainRenderPass,
			defaultShaders.meshPbrVertexShader,
			"plasma_button.frag.spv",
			pipelineInfo,
			false, // reuse main pbr pipeline layouts
			5	   // potential mesh count
		);
	}

	void App::SetupScene() 
	{
		// (1) Adjust lighting for this demo
		if ( pRenderInfo->pSceneLighting )
		{
			pRenderInfo->pSceneLighting->mainLight.intensity = 1.0f;
			pRenderInfo->pSceneLighting->ambientIntensity = 1.0f;

			pRenderInfo->pSceneLighting->tonemapping.setRenderMode( gamestate.currentRenderMode );

			// The night grid is HDR, so map it down rather than clipping
			pRenderInfo->pSceneLighting->tonemapping.setTonemapOperator( gamestate.currentToneMapper );
		}
	
		// RENDER MODELS (organized by depth, parallel processing using worker threads from thread pool manager)
		
		// (2) Define models to be used in this app
		assets.pHiltLeft = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.pbr );
		assets.pHiltRight = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.pbr );
		assets.pBladeLeft = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.bladePipeline );
		assets.pBladeRight = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.bladePipeline );
		assets.pButtonBottomLeft = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.buttonPipeline );
		assets.pButtonTopLeft = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.buttonPipeline );
		assets.pButtonBottomRight = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.buttonPipeline );
		assets.pButtonTopRight = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.buttonPipeline );

		// Set visibility for buttons
		assets.pButtonBottomLeft->isVisible = false;
		assets.pButtonTopLeft->isVisible = false;
		assets.pButtonBottomRight->isVisible = false;
		assets.pButtonTopRight->isVisible = false;

		// (3) Parallel load meshes using built-in thread pool manager
		// Mobile GPUs get ASTC hilt textures, desktop GPUs don't support them
		#if defined( XR_USE_PLATFORM_ANDROID ) || defined( XRAPP_STEAMOS )
			const std::string sSaber = "PreparedSaberAstc";
		#else
			const std::string sSaber = "PreparedSaber";
		#endif

		ParallelLoadMeshes( { 
			{ .pRenderModel = assets.pHiltLeft, .sFilename = sSaber + "/hilt.gltf", .scale = { 0.04f, 0.04f, 0.04f }, .sTextureDirectory = sSaber + "/textures" },
			{ .pRenderModel = assets.pHiltRight, .sFilename = sSaber + "/hilt.gltf", .scale = { 0.04f, 0.04f, 0.04f }, .sTextureDirectory = sSaber + "/textures" },
			{ .pRenderModel = assets.pBladeLeft, .sFilename = "Saber/blade.glb", .scale = { 0.04f, 0.04f, 0.04f } },
			{ .pRenderModel = assets.pBladeRight, .sFilename = "Saber/blade.glb", .scale = { 0.04f, 0.04f, 0.04f } },
			{ .pRenderModel = assets.pButtonBottomLeft, .sFilename = "Saber/btnbottom.glb", .scale = { 0.04f, 0.04f, 0.04f } },
			{ .pRenderModel = assets.pButtonTopLeft, .sFilename = "Saber/btntop.glb", .scale = { 0.04f, 0.04f, 0.04f } },
			{ .pRenderModel = assets.pButtonBottomRight, .sFilename = "Saber/btnbottom.glb", .scale = { 0.04f, 0.04f, 0.04f } },
			{ .pRenderModel = assets.pButtonTopRight, .sFilename = "Saber/btntop.glb", .scale = { 0.04f, 0.04f, 0.04f } },
		} );

		// (4) Define and load materials for each mesh

		// load materials for meshes where we don't need to update any material variables (scene lighting is always dynamic)
		ParallelLoadMaterials( {
			{ .pRenderModel = assets.pHiltLeft, .descriptorLayout = pipelines.pbrFragmentDescriptorLayout, .descriptorPool = pipelines.pbrFragmentDescriptorPool },
			{ .pRenderModel = assets.pHiltRight, .descriptorLayout = pipelines.pbrFragmentDescriptorLayout, .descriptorPool = pipelines.pbrFragmentDescriptorPool },
			{ .pRenderModel = assets.pButtonBottomLeft, .descriptorLayout = pipelines.pbrFragmentDescriptorLayout, .descriptorPool = pipelines.pbrFragmentDescriptorPool },
			{ .pRenderModel = assets.pButtonTopLeft, .descriptorLayout = pipelines.pbrFragmentDescriptorLayout, .descriptorPool = pipelines.pbrFragmentDescriptorPool },
			{ .pRenderModel = assets.pButtonBottomRight, .descriptorLayout = pipelines.pbrFragmentDescriptorLayout, .descriptorPool = pipelines.pbrFragmentDescriptorPool },
			{ .pRenderModel = assets.pButtonTopRight, .descriptorLayout = pipelines.pbrFragmentDescriptorLayout, .descriptorPool = pipelines.pbrFragmentDescriptorPool },
		});

		// load materials for meshes where we want dynamic updates to material variables
		assets.pBladeLeft->LoadMaterial( gamestate.vecMaterialData, pRenderInfo.get(), pipelines.pbrFragmentDescriptorLayout, pipelines.pbrFragmentDescriptorPool, pTextureManager.get() );
		gamestate.leftBladeMateriaDataId = gamestate.vecMaterialData.size() - 1;

		assets.pBladeRight->LoadMaterial( gamestate.vecMaterialData, pRenderInfo.get(), pipelines.pbrFragmentDescriptorLayout, pipelines.pbrFragmentDescriptorPool, pTextureManager.get() );
		gamestate.rightBladeMateriaDataId = gamestate.vecMaterialData.size() - 1;

		// (5) Init mesh buffers
		assets.pHiltLeft->InitBuffers();
		assets.pHiltRight->InitBuffers();
		assets.pBladeLeft->InitBuffers();
		assets.pBladeRight->InitBuffers();
		assets.pButtonBottomLeft->InitBuffers();
		assets.pButtonTopLeft->InitBuffers();
		assets.pButtonBottomRight->InitBuffers();
		assets.pButtonTopRight->InitBuffers();

		// (6) Add all meshes to render info for rendering (arranged sequentially as per desired depth draw)
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pHiltLeft ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pHiltRight ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pBladeLeft ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pBladeRight ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pButtonBottomLeft ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pButtonTopLeft ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pButtonBottomRight ) );
		pRenderInfo->vecRenderables.push_back( dynamic_cast< CRenderable * >( assets.pButtonTopRight ) );

		// (7) Night grid lighting, it lights the hilts and the backdrop shaders take their brightness from it
		const auto iblBytes = ReadBinaryFile(
		#ifdef XR_USE_PLATFORM_ANDROID
			m_pRender->GetAppInstance()->GetAssetManager(),
		#endif
			"PreparedNightGrid/night_grid.ibl" );

		assets.pNightLighting = std::make_shared< CEnvironmentLighting >();
		const auto environment = DecodeEnvironment( { reinterpret_cast< const uint8_t * >( iblBytes.data() ), iblBytes.size() } );
		if ( assets.pNightLighting->Init( m_pRender->GetLogicalDevice(), m_pRender->GetPhysicalDevice(), m_pRender->GetCommandPool(), m_pXrSession->GetVulkan()->GetVkQueue_Graphics(), environment ) != VK_SUCCESS ||
			 pRenderInfo->SetEnvironment( assets.pNightLighting, 1.f, 0.f ) != VK_SUCCESS )
			LogError( m_pXrInstance->GetAppName(), "Unable to set up the night grid lighting" );

		// (8) Baked night sky cubemap
		const auto skyBytes = ReadBinaryFile(
		#ifdef XR_USE_PLATFORM_ANDROID
			m_pRender->GetAppInstance()->GetAssetManager(),
		#endif
			"PreparedNightGrid/night_grid.sky" );

		auto sky = DecodeBackground( { reinterpret_cast< const uint8_t * >( skyBytes.data() ), skyBytes.size() } );
		if ( pTextureManager->CreateCubeTextureFromData( assets.skyTexture, VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, sky.pixels.data(), sky.size ) != VK_SUCCESS )
			LogError( m_pXrInstance->GetAppName(), "Unable to upload the night sky" );

		// (9) Backdrop meshes, generated rather than loaded
		uint32_t unBackdropPool = 0;
		pRenderInfo->pDescriptors->CreateDescriptorPool( unBackdropPool, pipelines.pbrFragmentDescriptorLayout, 4 * pRenderInfo->GetFramesInFlight() );

		assets.pSky = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.sky );
		assets.pFloor = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, pipelines.floor );
		assets.pStars = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, m_unStarsPipeline );
		assets.pShootingStar = new CRenderModel( m_pXrSession.get(), pRenderInfo.get(), pipelines.pbrLayout, m_unStarsPipeline );

		assets.pSky->textures = { assets.skyTexture };
		SBackdrop::InitSky( *assets.pSky, 0 );
		SBackdrop::InitFloor( *assets.pFloor );
		SBackdrop::InitStars( *assets.pStars );
		m_shootingStar.Init( *assets.pShootingStar, 0 );

		// (10) Load materials, the sky's carries the cubemap
		std::vector< SMaterialUBO * > skyMaterial;
		if ( assets.pSky->LoadMaterial( skyMaterial, pRenderInfo.get(), pipelines.pbrFragmentDescriptorLayout, unBackdropPool, pTextureManager.get() ) != 1 ||
			 assets.pFloor->LoadMaterial( pRenderInfo.get(), pipelines.pbrFragmentDescriptorLayout, unBackdropPool, pTextureManager.get() ) != 1 ||
			 assets.pStars->LoadMaterial( pRenderInfo.get(), pipelines.pbrFragmentDescriptorLayout, unBackdropPool, pTextureManager.get() ) != 1 ||
			 assets.pShootingStar->LoadMaterial( pRenderInfo.get(), pipelines.pbrFragmentDescriptorLayout, unBackdropPool, pTextureManager.get() ) != 1 )
			LogError( m_pXrInstance->GetAppName(), "Unable to set up the backdrop materials" );

		// (11) Background keeps list order, so the floor's depth is in place before the sky, then stars blend over it
		for ( auto pBackdrop : { assets.pFloor, assets.pSky, assets.pStars, assets.pShootingStar } )
		{
			pBackdrop->renderQueue = ERenderQueue::Background;
			pBackdrop->InitBuffers();
			pRenderInfo->vecRenderables.push_back( pBackdrop );
		}

		assets.pShootingStar->isVisible = false;
		m_backdropStarted = std::chrono::steady_clock::now();
	}

	void App::UpdateBackdrop()
	{
		if ( !assets.pSky )
			return;

		XrSpaceLocation head { XR_TYPE_SPACE_LOCATION };
		if ( XR_FAILED( xrLocateSpace( m_pXrSession->GetHmdSpace(), m_pXrSession->GetAppSpace(), pRenderInfo->state.frameState.predictedDisplayTime, &head ) ) )
			return;

		// Keep the sky centred on the head so it reads as distant
		if ( head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT )
			assets.pSky->instances[ 0 ].pose.position = assets.pStars->instances[ 0 ].pose.position = assets.pShootingStar->instances[ 0 ].pose.position = head.pose.position;

		// Passthrough keeps the grid floor over the camera feed and hides the sky
		assets.pSky->isVisible = assets.pStars->isVisible = !m_bPassthroughView;

		const float seconds = std::chrono::duration< float >( std::chrono::steady_clock::now() - m_backdropStarted ).count();
		assets.pShootingStar->isVisible = m_shootingStar.Update( assets.pShootingStar->vertices, seconds, head.pose.orientation ) && !m_bPassthroughView;
		if ( assets.pShootingStar->isVisible )
			assets.pShootingStar->UpdateVertexBuffer();
	}

	void App::ProcessXrEvents( XrEventDataBaseHeader &xrEventDataBaseheader ) 
	{
		ProcessEvents_SessionState( xrEventDataBaseheader );
		ProcessEvents_Vismasks( xrEventDataBaseheader );
	}

	bool App::StartRenderFrame()
	{
		if ( GetSession()->GetState() >= XR_SESSION_STATE_READY )
		{

			// Set up state before submitting to render thread
#ifndef EXCLUDE_FB_PASSTHROUGH
			SetPassthroughFrame( pRenderInfo->state, GetPassthrough() );
#else
			SetOpaqueFrame( pRenderInfo->state );
#endif

			// Submit actual render work to render thread
			return GetRender()->StartRenderFrame( pRenderInfo.get() );
		}

		return false;
	}

	void App::EndRenderFrame() 
	{ 
		GetRender()->EndRenderFrame( mainRenderPass, pRenderInfo.get(), vecMasks ); 
	}

	void App::ActionCallback_SetControllerActive( SAction *pAction, uint32_t unActionStateIndex ) const
	{
		bool bState = pAction->vecActionStates[ unActionStateIndex ].statePose.isActive;

		if ( unActionStateIndex == 0 )
		{
			if ( assets.pHiltLeft )
				assets.pHiltLeft->isVisible = bState;

			if ( assets.pBladeLeft )
				assets.pBladeLeft->isVisible = bState;

			return;
		}
		
		if ( unActionStateIndex == 1 )
		{
			if ( assets.pHiltRight )
				assets.pHiltRight->isVisible = bState;

			if ( assets.pBladeRight )
				assets.pBladeRight->isVisible = bState;

			return;
		}
	}

	void App::ActionCallback_ScaleBlade( SAction *pAction, uint32_t unActionStateIndex ) 
	{ 
		XrActionStateFloat state = pAction->vecActionStates[ unActionStateIndex ].stateFloat;
		
		if ( state.isActive )
		{
			XrVector3f &scale = unActionStateIndex == 0 ? assets.pBladeLeft->instances[ 0 ].scale : assets.pBladeRight->instances[ 0 ].scale;

			float displayRate = 72.0f;
#ifndef EXCLUDE_FB_DISPLAY_REFRESH
			if ( GetDisplayRate() )
				displayRate = GetDisplayRate()->GetCurrentRefreshRate( GetSession()->GetXrSession() );
#endif

			bool isScaling = ScaleBlade( scale, state.currentState, displayRate );

			if ( isScaling && pHapticAction )
				ActionHaptic( pHapticAction, unActionStateIndex );
		}
	}

	void App::ActionCallback_CycleRenderMode( SAction *pAction, uint32_t unActionStateIndex ) 
	{
		// Update button visibility
		bool &bState = unActionStateIndex == 0 ? assets.pButtonBottomLeft->isVisible : assets.pButtonBottomRight->isVisible;
		bState = pAction->vecActionStates[ unActionStateIndex ].stateBoolean.currentState;

		if ( !bState )
			return;

		// Cycle through render mode and tone mapping functions
		gamestate.CycleRenderMode();
		pRenderInfo->pSceneLighting->tonemapping.setRenderMode( gamestate.currentRenderMode );
		pRenderInfo->pSceneLighting->tonemapping.setTonemapOperator( gamestate.currentToneMapper );
	}

	void App::ActionCallback_TogglePassthrough( SAction *pAction, uint32_t unActionStateIndex ) 
	{ 
		// Update button visibility
		bool &bState = unActionStateIndex == 0 ? assets.pButtonTopLeft->isVisible : assets.pButtonTopRight->isVisible;
		bState = pAction->vecActionStates[ unActionStateIndex ].stateBoolean.currentState;

#ifndef EXCLUDE_FB_PASSTHROUGH
		// Switch between the night sky and passthrough, the grid floor stays in both
		if ( bState )
		{	
			m_bPassthroughView = !m_bPassthroughView;
			if ( GetPassthrough() && m_bPassthroughView )
				GetPassthrough()->Start();
			else if ( GetPassthrough() )
				GetPassthrough()->Stop();
		}
#endif
	}

	void App::ActionHaptic( SAction *pAction, uint32_t unActionStateIndex ) const
	{
		if ( !pInput )
			return;

		// Haptic params (these are also params of the GenerateHaptic() function
		// adding here for visibility
		uint64_t unDuration = XR_MIN_HAPTIC_DURATION;
		float fAmplitude = 0.5f;
		float fFrequency = XR_FREQUENCY_UNSPECIFIED;

		// Check if the action has subpaths
		if ( !pAction->vecSubactionpaths.empty() )
		{
			pInput->GenerateHaptic( pAction->xrActionHandle, pAction->vecSubactionpaths[ unActionStateIndex ], unDuration, fAmplitude, fFrequency );
		}
		else
		{
			pInput->GenerateHaptic( pAction->xrActionHandle, XR_NULL_PATH, unDuration, fAmplitude, fFrequency );
		}
	}


} // namespace app
