gfx/misc/hbox
{
	nopicmip

	{
		map gfx/misc/hbox.tga
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

gfx/misc/hbox_nocull
{
	nopicmip
	cull none

	{
		map gfx/misc/hbox.tga
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

sprites/frozenFoeTag
{
  nomipmaps
  nopicmip
  {
    map sprites/frozenFoeTag2.tga
    blendFunc blend
    rgbgen vertex
  }
}

sprites/foe
{
	nomipmaps
	nopicmip
	{
	map sprites/foe2.tga
    blendFunc GL_ONE GL_ONE
    rgbgen entity
	}
}

sprites/foeNew2
{
	nomipmaps
	nopicmip
	{
	map sprites/foeNew.tga
    blendfunc blend
    rgbgen entity
	}
}

textures/effects/frozen
{
  deformvertexes wave 100 sin 3 0 0 0
  {
    map textures/effects/frozen.tga
    blendFunc GL_ONE GL_ONE
		tcGen environment
    tcmod rotate 30
    tcmod scroll 1 .1
    rgbGen entity
  }
}

textures/effects/frozenNew
{
  deformvertexes wave 100 sin 1.15 0 0 0
  {
    map textures/effects/frozen2.tga
    blendFunc GL_SRC_ALPHA GL_ONE
	tcGen environment
    tcmod rotate 30
    tcmod scroll 0.4 .1
    rgbGen entity
  }
}

// Honey Bunny QT's wet melting ice 
textures/effects/frozenNew2
{
    // inflate the model by 1.15 units
    deformvertexes wave 100 sin 1.15 0 0 0
    
    // physics and rendering rules
    surfaceparm trans
    surfaceparm nolightmap
    surfaceparm slick      

    // the milky inner frost
    {
        map textures/effects/milky-ice.tga
        blendFunc blend
        tcMod turb 0 0.05 0 0.1
        rgbGen entity
    }

    // the ice scratches
    {
        map textures/effects/scratches.tga
        tcMod scroll 0.001  0.003
        blendFunc add 
    }

    // the hard glass reflection (ambient)
    {
        map textures/effects/tinfx2c.tga
        tcGen environment 
        blendFunc add
        rgbGen wave sin 0.5 0 0 0
    }

    // the "wet jesus" hack (dynamic specular if this even works)
    {
        map textures/effects/drops.tga
        blendFunc GL_SRC_ALPHA GL_ONE
        alphaGen lightingSpecular
        tcMod scroll 0 -0.05
        rgbGen entity
    }
}

damageIndicator2
{
	sort nearest
	nopicmip
	{
		clampmap gfx/2d/damage_indicator2.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

//first person  Gun (cg_drawgun 3 shader)

firstPersonGun 
{
	sort nearest
    {
        map gfx/2d/white64.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        rgbGen entity
		alphaGen entity
    }
}

// fullbright shaders
// for player model
fBright
{
	{
		map $whiteimage
		blendFunc GL_ONE GL_ZERO
		rgbGen entity
	}
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identityLighting
	}
}

fBrightVertexLight
{
	{
		map $whiteimage
		blendFunc GL_ONE GL_ZERO
		rgbGen entity
	}
}

// for weapons and items
fBrightItems
{
	{
		map $whiteimage
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen entity
		alphaGen entity
	}
}

specXrayOccluded
{
	nopicmip
	{
		map $whiteimage
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen entity
		alphaGen entity
	}
}

// obituaries
ObituariesSkull {
	nopicmip
    {
        map icons/obituaries/ObituariesSkull.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        rgbGen identity
		alphaGen vertex
    }
}

ObituariesFallenCrashed {
	nopicmip
    {
        map icons/obituaries/fallencrashed.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
        rgbGen identity
		alphaGen vertex
    }
}

ObituariesFalling {
	nopicmip
    {
        map icons/obituaries/falling.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
        rgbGen identity
		alphaGen vertex
    }
}

ObituariesDrowned {
	nopicmip
    {
        map icons/obituaries/drowned.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
        rgbGen identity	
		alphaGen vertex
    }
}

ObituariesLava {
	nopicmip
    {
        map icons/obituaries/lava.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
        rgbGen identity
		alphaGen vertex
    }
}

ObituariesTelefrag {
	nopicmip
    {
        map icons/obituaries/telefrag.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
        rgbGen identity
		alphaGen vertex
    }
}

ObituariesMelted {
	nopicmip
    {
        map icons/obituaries/melted.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
        rgbGen identity
		alphaGen vertex
    }
}

ObituariesDirectHit
{
	nopicmip
	{
		clampMap icons/obituaries/targetHit.tga
		blendFunc blend
		rgbGen exactVertex
		alphaGen vertex
	}
}

ObituariesDroppedEnvirosuit
{
	nopicmip
	{
		map icons/envirosuit.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen	vertex
	}
    {
       map icons/obituaries/droppedPu.tga
       blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
       rgbGen identity
       alphaGen vertex
    }
}

ObituariesDroppedQuad
{
	nopicmip
	{
		map icons/quad.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen vertex

	}
    {
       map icons/obituaries/droppedPu.tga
       blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
       rgbGen identity
       alphaGen vertex
    }
}

ObituariesDroppedHaste
{
	nopicmip
	{
		map icons/haste.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen vertex
	}
    {
       map icons/obituaries/droppedPu.tga
       blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
       rgbGen identity
       alphaGen vertex
    }
}

ObituariesDroppedInvis
{
	nopicmip
	{
		map icons/invis.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen vertex
	}
    {
       map icons/obituaries/droppedPu.tga
       blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
       rgbGen identity
       alphaGen vertex
    }
}

ObituariesDroppedRegen
{
	nopicmip
	{
		map icons/regen.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen vertex
	}
    {
       map icons/obituaries/droppedPu.tga
       blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
       rgbGen identity
       alphaGen vertex
    }
}

ObituariesDroppedFlight
{
	nopicmip
	{
		map icons/flight.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen vertex
	}
    {
       map icons/obituaries/droppedPu.tga
       blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
       rgbGen identity
       alphaGen vertex
    }
}

ObituariesDroppedFlag
{
	nomipmaps
	nopicmip
	{
		map sprites/teamTasks/flag.tga
		blendfunc blend
		rgbgen vertex
	}
	{
		map icons/obituaries/droppedPu.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen identity
		alphaGen vertex
	}
}

hboxNew
{
	nopicmip
	{
		map *white
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

hboxNew_nocull
{
	nopicmip
	cull none
	{
		map *white
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

hboxNew_cullback
{
	nopicmip
	cull back
	{
		map *white
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

// Blend all pickup layers after opaque geometry, before the outline depth mask.
beBrightItemEarly
{
	sort 3.5
	{
		map $whiteimage
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen entity
		alphaGen entity
	}
}

beBrightItemEarlyAlt
{
	sort 3.5
	{
		map textures/effects/envmapghost.jpg
		blendFunc GL_SRC_ALPHA GL_ONE
		tcMod rotate 30
		tcMod scroll 1 .1
		rgbGen entity
		alphaGen entity
	}
}

// Preserve the background under translucent bright models. Write their depth
// after opaque geometry and before the outline shells and bright color passes.
beBrightOutlineDepth
{
	sort 4
	{
		map $whiteimage
		blendFunc GL_ZERO GL_ONE
		depthWrite
	}
}

// QLA fallback and smooth widths. Keep in sync with CG_BrightOutlineShader.
beBrightOutlineFallback0
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.4 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback1
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.6 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback2
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.9 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback3
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.3 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback4
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.8 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback5
{
	sort 5
	cull back
	deformVertexes wave 100 sin 2.5 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback6
{
	sort 5
	cull back
	deformVertexes wave 100 sin 3.5 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutlineFallback7
{
	sort 5
	cull back
	deformVertexes wave 100 sin 5 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline0
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.25 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline1
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.288 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline2
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.331 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline3
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.38 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline4
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.437 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline5
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.503 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline6
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.578 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline7
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.665 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline8
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.765 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline9
{
	sort 5
	cull back
	deformVertexes wave 100 sin 0.879 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline10
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.011 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline11
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.163 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline12
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.338 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline13
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.538 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline14
{
	sort 5
	cull back
	deformVertexes wave 100 sin 1.769 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline15
{
	sort 5
	cull back
	deformVertexes wave 100 sin 2.034 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline16
{
	sort 5
	cull back
	deformVertexes wave 100 sin 2.339 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline17
{
	sort 5
	cull back
	deformVertexes wave 100 sin 2.69 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline18
{
	sort 5
	cull back
	deformVertexes wave 100 sin 3.094 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline19
{
	sort 5
	cull back
	deformVertexes wave 100 sin 3.558 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline20
{
	sort 5
	cull back
	deformVertexes wave 100 sin 4.092 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline21
{
	sort 5
	cull back
	deformVertexes wave 100 sin 4.705 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline22
{
	sort 5
	cull back
	deformVertexes wave 100 sin 5.411 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline23
{
	sort 5
	cull back
	deformVertexes wave 100 sin 6.223 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline24
{
	sort 5
	cull back
	deformVertexes wave 100 sin 7.156 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline25
{
	sort 5
	cull back
	deformVertexes wave 100 sin 8.23 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline26
{
	sort 5
	cull back
	deformVertexes wave 100 sin 9.464 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline27
{
	sort 5
	cull back
	deformVertexes wave 100 sin 10.884 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline28
{
	sort 5
	cull back
	deformVertexes wave 100 sin 12.516 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline29
{
	sort 5
	cull back
	deformVertexes wave 100 sin 14.394 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline30
{
	sort 5
	cull back
	deformVertexes wave 100 sin 16.553 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beBrightOutline31
{
	sort 5
	cull back
	deformVertexes wave 100 sin 19.036 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

// Screen-space player outlines. Widths match be_outline.h.
beOutlineS0
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.250 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS1
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.287 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS2
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.331 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS3
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.380 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS4
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.437 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS5
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.503 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS6
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.578 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS7
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.665 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS8
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.765 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS9
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.879 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS10
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.011 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS11
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.163 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS12
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.338 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS13
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.538 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS14
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.769 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS15
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 2.034 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS16
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 2.339 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS17
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 2.690 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS18
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 3.094 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS19
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 3.558 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS20
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 4.092 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS21
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 4.705 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS22
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 5.411 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS23
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 6.223 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS24
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 7.156 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS25
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 8.230 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS26
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 9.464 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS27
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 10.884 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS28
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 12.516 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS29
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 14.394 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS30
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 16.553 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutlineS31
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 19.036 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline0
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.400 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline1
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.600 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline2
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 0.900 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline3
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.300 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline4
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 1.800 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline5
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 2.500 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline6
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 3.500 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

beOutline7
{
	nopicmip
	cull back
	deformVertexes wave 100 sin 5.000 0 0 0
	{
		map $whiteimage
		rgbGen entity
	}
}

outlineMedium
{
	nopicmip
  	nomipmaps
    deformVertexes wave 1 sin 1.1 0 0 0
	cull back
	{
		map *white
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen entity	
	}
}   

outlineThin
{
	nopicmip
  	nomipmaps
    deformVertexes wave 1000 sin 0.45 0 1000 1
	cull back
	{
		map *white
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen entity	
	}
}

// cg_altPlasma
// 2 (BE)
plasmaExplosion_old
{
	nopicmip
  	nomipmaps
	cull disable
	{
		clampmap models/weaphits/plasmaboom_old.tga
		blendfunc add
                tcMod stretch triangle .6 0.1 0 8
                tcmod rotate 999
                rgbGen wave inversesawtooth 0 1 0 1.5
	}
}

sprites/plasma_old
{
	nopicmip
  	nomipmaps
	cull disable
	{
		clampmap sprites/plasma_old.tga
		blendfunc GL_ONE GL_ONE
                tcMod rotate 931
	}
}

gfx/damage/plasma_mrk_be
{
	nopicmip
  	nomipmaps
	polygonOffset
	{
		map gfx/damage/plasma_mrk_be.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

// 3 (QL-like)
sprites/plasmaQL
{
	nopicmip
  	nomipmaps
	cull disable
	{
		clampmap sprites/plasmaQL.jpg
		blendfunc add
                tcMod rotate 931
	}
}

plasmaExplosionQL
{
	nopicmip
	cull disable
	{
		clampmap models/weaphits/plasmaboom_ql.jpg
		blendfunc add
                tcMod stretch triangle .6 0.1 0 8
                tcmod rotate 999
                rgbGen wave inversesawtooth 0 1 0 1.5
	}
}

// new blood (cg_oldBlood 0), cg_damageDraw 1 screen splat
beBloodScreen
{
	sort nearest
	nopicmip
	nomipmaps
	{
		clampmap gfx/damage/be_blood_screen.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

// hit spurt — new bloodExplosion (tint/alpha from code)
beBloodExplosion
{
	cull disable
	nopicmip
	{
		animmap 5 models/weaphits/be_blood201.tga models/weaphits/be_blood202.tga models/weaphits/be_blood203.tga models/weaphits/be_blood204.tga models/weaphits/be_blood205.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

beBloodExplosionNoPicMip
{
	cull disable
	nopicmip
	nomipmaps
	{
		animmap 5 models/weaphits/be_blood201.tga models/weaphits/be_blood202.tga models/weaphits/be_blood203.tga models/weaphits/be_blood204.tga models/weaphits/be_blood205.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

// wall marks — new bloodMark
beBloodMark
{
	nopicmip
	polygonOffset
	{
		clampmap gfx/damage/be_blood_stain.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

// gib trail — new bloodTrail (random 1 of 2 in code)
beBloodTrail
{
	nopicmip
	entityMergable
	{
		clampmap gfx/damage/be_blood_sprut_1.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

beBloodTrail2
{
	nopicmip
	entityMergable
	{
		clampmap gfx/damage/be_blood_sprut_2.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

// cg_altBlood
bloodExplosionNew
{
	nopicmip
  	nomipmaps
	{
		map gfx/damage/altBlood.jpg
		blendfunc add
		rgbGen entity
	}
}

gfx/2d/arrow_down
{
    {
       map gfx/2d/arrow.tga
       blendFunc blend
       rgbGen vertex
    }
}

gfx/2d/arrow_up
{
    {
       map gfx/2d/arrow.tga
       blendFunc blend
	   tcMod transform -1 0 0 -1 1 1
       rgbGen vertex
    }
}

markShadowNew
{
	nopicmip
  	nomipmaps
	polygonOffset
	{
		map gfx/damage/altShadow.tga
		blendfunc add
		rgbGen vertex
	}	
}

markShadowNew2
{
	nopicmip
  	nomipmaps
	polygonOffset
	{
		clampmap gfx/damage/altShadow2.tga
		blendfunc add
		rgbGen vertex
		tcmod rotate 50
	}	
}

markShadowNew3
{
	nopicmip
  	nomipmaps
	polygonOffset
	{
		map gfx/damage/shadow_fx02.tga
		blendfunc add
		rgbGen vertex
	}	
}

// temporal accuracy
tempAcc_LG_Icon 
{
    {
        map icons/interim.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        rgbGen identity
    }
    {
        map icons/iconw_lightning.tga
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        rgbGen identity
    }
}

disconnectedNew
{
	nopicmip
	{
		map gfx/2d/net.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
        depthWrite
		rgbGen vertex
	}
}

grenadeCPMANew
{
	nopicmip
    cull none
    {
        map models/ammo/grenadecpmanew_inv.tga
        rgbGen entity
        alphaGen entity
        blendFunc GL_ONE GL_ZERO
    }

    {
        map models/ammo/grenadecpmanew.tga
        rgbGen identity
        alphaGen vertex
        blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
    }
}

snowflake
{
	sort	underwater
	cull none
	entityMergable
	{
		map sprites/frozenFoeTag2.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen		vertex
		alphaGen	vertex
	}
}

// the dynamic light of the game on a flake (CG_AddSnow): added on top of it.
// Same sort as snowflake and drawn after it, so it is registered right after "snowflake"
snowflakeLit
{
	sort	underwater
	cull none
	entityMergable
	{
		map sprites/frozenFoeTag2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen		vertex
		alphaGen	vertex
	}
}

altFullBrightShader
{
	sort nearest
    {
        map textures/effects/envmapghost.jpg
        blendfunc GL_SRC_ALPHA GL_ONE
	    tcmod rotate 30
        tcmod scroll 1 .1
        rgbGen entity
	    alphaGen entity
    }
}

// cg_shadowItems only (same look as altFullBrightShader / flag2Fullbright2, separate names)
beShadowItem
{
	sort nearest
	{
		map textures/effects/envmapghost.jpg
		blendfunc GL_SRC_ALPHA GL_ONE
		tcmod rotate 30
		tcmod scroll 1 .1
		rgbGen entity
		alphaGen entity
	}
}

beShadowItemFlag
{
	cull none
	sort nearest
	{
		map textures/effects/envmapghost.jpg
		blendfunc GL_SRC_ALPHA GL_ONE
		tcmod rotate 30
		tcmod scroll 1 .1
		rgbGen entity
		alphaGen entity
	}
}

bePassPlayer
{
	sort nearest
	{
		map textures/effects/envmapghost.jpg
		blendfunc GL_SRC_ALPHA GL_ONE
		tcmod rotate 30
		tcmod scroll 1 .1
		rgbGen entity
		alphaGen entity
	}
}

models/weapons2/grapple2/ball
{
	//novlcollapse
	nopicmip
	{
		map models/weapons2/grapple2/ball.jpg
		blendFunc GL_ONE GL_ZERO
		tcGen environment
		rgbGen lightingDiffuse
	}
}

models/weapons2/grapple2/spikes
{
	//novlcollapse
	nopicmip
	{
		map models/weapons2/grapple2/spikes.jpg
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		tcGen environment
		rgbGen lightingDiffuse
	}
}

grappleRope
{
	//novlcollapse
	nopicmip
	cull none
	{
		map models/weapons2/grapple2/grapplerope.tga
		blendfunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
	}
}

weapons/fragEffect
{
  nopicmip  
    {
    map models/weapons2/fragEffect.tga
    blendFunc GL_ONE GL_ONE
    tcmod scroll -1.5 0
    rgbGen entity
  }
}


// cg_lightningImpact with a custom beam color
models/weaphits/electric_color
{
	cull disable
	{
		clampmap models/weaphits/electric_color.tga
		tcMod rotate 360
		blendFunc GL_ONE GL_ONE
		rgbGen entity
	}
	{
		clampmap models/weaphits/electric_color2.tga
		tcMod rotate 360
		blendFunc GL_ONE GL_ONE
		rgbGen identity
	}
}

// From nemesis for cg_altPlasma 0/1/3
sprites/plasma_color
{
	cull disable
	{
		clampmap sprites/plasma_color.tga
		blendfunc GL_ONE GL_ONE
                tcMod rotate 931
			rgbgen entity
	}
    	{
		clampmap sprites/plasma_color2.tga
		blendfunc GL_ONE GL_ONE
                tcMod rotate 931
	}
}

// cg_smokeNew 1. Created/edited by diwoc for Black edition, 2024
smokePuffNew
{
	nopicmip
	nomipmaps
	cull none
	entityMergable
	{
		map gfx/misc/smokepuff3_new.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen		vertex
		alphaGen	vertex
	}
}

frozenGibTrail
{
	nopicmip
	nomipmaps
	cull none
	entityMergable
	{
		map gfx/misc/frozen_gib_trail.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

hasteSmokePuffNew
{
	nopicmip
	nomipmaps
	cull none
	entityMergable
	{
		map gfx/misc/smokepuff3_new.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen		vertex
		alphaGen	vertex
	}
}

// Muzzle flashes that can be colored: _color takes the entity color, _color2 stays white
models/weapons2/gauntlet/gauntlet3_color
{
	cull disable
	sort additive
	{
		animMap 10 models/weapons2/gauntlet/gauntlet3_color.jpg models/weapons2/gauntlet/gauntlet4_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		animMap 10 models/weapons2/gauntlet/gauntlet3_color2.jpg models/weapons2/gauntlet/gauntlet4_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/machinegun/f_machinegun_color
{
	sort additive
	cull disable
	{
		map models/weapons2/machinegun/f_machinegun_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		map models/weapons2/machinegun/f_machinegun_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/shotgun/f_shotgun_color
{
	sort additive
	cull disable
	{
		map models/weapons2/shotgun/f_shotgun_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		map models/weapons2/shotgun/f_shotgun_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/grenadel/f_grenadel_color
{
	sort additive
	cull disable
	{
		map models/weapons2/grenadel/f_grenadel_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		map models/weapons2/grenadel/f_grenadel_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/rocketl/f_rocketl_color
{
	sort additive
	cull disable
	{
		map models/weapons2/rocketl/f_rocketl_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		map models/weapons2/rocketl/f_rocketl_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/lightning/f_lightning_color
{
	sort additive
	cull disable
	{
		map models/weapons2/lightning/f_lightning_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		map models/weapons2/lightning/f_lightning_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/plasma/f_plasma_color
{
	sort additive
	cull disable
	{
		map models/weapons2/plasma/f_plasma_color.jpg
		blendfunc GL_ONE GL_ONE
		rgbgen entity
	}
	{
		map models/weapons2/plasma/f_plasma_color2.jpg
		blendfunc GL_ONE GL_ONE
	}
}

models/weapons2/bfg/f_bfg_color
{
	sort additive
	cull disable
	{
		clampmap models/weapons2/bfg/f_bfg_color.jpg
		blendfunc GL_ONE GL_ONE
		tcmod rotate 360
		rgbgen entity
	}
	{
		clampmap models/weapons2/bfg/f_bfg_color2.jpg
		blendfunc GL_ONE GL_ONE
		tcmod rotate 360
	}
	{
		clampmap models/weapons2/bfg/f_bfg2_color.jpg
		blendfunc GL_ONE GL_ONE
		tcmod rotate -129
		rgbgen entity
	}
	{
		clampmap models/weapons2/bfg/f_bfg2_color2.jpg
		blendfunc GL_ONE GL_ONE
		tcmod rotate -129
	}
}

// cg_drawSpawns 2 — client-only spawn markers (color via entity, no weapon plasma shader)
sprites/spawn_mark_plasma
{
	cull disable
	{
		clampmap sprites/spawn_mark_plasma.jpg
		blendfunc GL_ONE GL_ONE
		tcMod rotate 931
		rgbgen entity
	}
	{
		clampmap sprites/spawn_mark_plasma2.jpg
		blendfunc GL_ONE GL_ONE
		tcMod rotate 931
		rgbgen entity
	}
}

plasmaExplosion2
{
	cull disable
	{
		clampmap models/weaphits/plasmaboom_color.tga
		blendfunc add
                tcMod stretch triangle .6 0.1 0 8
                tcmod rotate 999
                rgbGen wave inversesawtooth 0 1 0 1.5
                rgbGen entity
	}
}

// For cg_altPlasma 2
sprites/plasma_color_old
{
	cull disable
	{
		clampmap sprites/plasma_old_color.tga
		blendfunc GL_ONE GL_ONE
                tcMod rotate 931
			rgbgen entity
	}
    {
		clampmap sprites/plasma_old_color2.tga
		blendfunc GL_ONE GL_ONE
                tcMod rotate 931
	}
}

plasmaExplosion2_old
{
	cull disable
	{
		clampmap models/weaphits/plasmaboom_old_color.tga
		blendfunc add
                tcMod stretch triangle .6 0.1 0 8
                tcmod rotate 999
                rgbGen wave inversesawtooth 0 1 0 1.5
                rgbGen entity
	}
}

teleporterStars
{
    nopicmip
    nomipmaps
	cull none
	{
		map gfx/misc/stars.jpg
		blendFunc add
		tcMod transform 0.707 -0.707 0.707 0.707 0 0
		tcMod scroll 0 1
		tcMod scale 2 2
		rgbGen entity
	}
}

gfx/2d/hudres/rounded/bar_fill1
{
	nopicmip
	{
		map gfx/2d/hudres/rounded/bar_fill1.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/2d/hudres/rounded/bar_border1
{
	nopicmip
	{
		map gfx/2d/hudres/rounded/bar_border1.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/2d/hudres/rounded/bar_fill2
{
	nopicmip
	{
		map gfx/2d/hudres/rounded/bar_fill2.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/2d/hudres/rounded/bar_border2
{
	nopicmip
	{
		map gfx/2d/hudres/rounded/bar_border2.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

models/players/spawn
{
	deformVertexes wave 100 sin 0 0 0 0
	{
		map textures/effects/quadmapmono.tga
		blendfunc GL_ONE GL_ONE
		tcGen environment
		tcmod rotate 30
		tcmod scroll 1 .1
		rgbGen entity
	}
	{
		map textures/effects/quadmapmono2.tga
		blendfunc GL_ONE GL_ONE
		tcGen environment
		tcmod rotate 30
		tcmod scroll 1 .1
		rgbGen entity
	}
}

sprites/balloonNew2
{
	nomipmaps
	nopicmip
	{
		map sprites/balloonNew.tga
		blendfunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}



//
// powerup icons
//
icons/envirosuit
{
	nopicmip
	{
		map icons/envirosuit.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}
icons/quad
{
	nopicmip
	{
		map icons/quad.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}
icons/haste
{
	nopicmip
	{
		map icons/haste.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}
icons/invis
{
	nopicmip
	{
		map icons/invis.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}
icons/regen
{
	nopicmip
	{
		map icons/regen.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}
icons/flight
{
	nopicmip
	{
		map icons/flight.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		alphaGen	vertex
	}
}

//===================================================

// killcam: the blinking play icon before "REPLAY"; mipmapped, drawn small
gfx/2d/hudres/killcamReplay
{
	nopicmip
	{
		map gfx/2d/hudres/play.tga
		blendFunc blend
		rgbGen vertex
		alphaGen vertex
	}
}

gibspark
{
	nopicmip
	{
		map models/gibs/sphere.png
		blendfunc add
	}
}

osp2/electroFlash
{
	nopicmip
	cull disable
	entityMergable		// allow all the sprites to be merged together
	{
		animmap 10 gfx/osp2/electro/deathspike6.jpg gfx/osp2/electro/deathspike7.jpg gfx/osp2/electro/deathspike8.jpg gfx/osp2/electro/deathspike9.jpg gfx/osp2/electro/deathspike10.jpg gfx/osp2/electro/deathspike11.jpg
		blendfunc add
        rgbGen wave sawtooth .2 0.5 0 1
	}
	{
		animmap 10 gfx/osp2/electro/deathspike7.jpg gfx/osp2/electro/deathspike8.jpg gfx/osp2/electro/deathspike9.jpg gfx/osp2/electro/deathspike10.jpg gfx/osp2/electro/deathspike11.jpg
		blendfunc add
        rgbGen wave sawtooth .2 0.5 0 1
	}
	{
		clampmap gfx/osp2/electro/deathspike12.jpg
		blendfunc add
        tcMod stretch triangle .4 0.05 0 6
        tcmod rotate 500
        rgbGen wave inversesawtooth 0 1 0 1.5
	}
	{
		clampmap gfx/osp2/electro/pop2.png
		blendfunc add
        tcMod stretch triangle .6 0.1 0 6
        tcmod rotate -300
        rgbGen wave inversesawtooth 0.4 0.2 0 1.5
	}
}

osp2/electroTracer
{
	nopicmip
	cull none
	{
		map	gfx/osp2/electro/tracer2.jpg
		blendfunc add
	}
}
