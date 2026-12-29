// cg_lightningOpaque below 1. Keep the original additive shaders at full opacity
// because GL_SRC_ALPHA also multiplies by the texture alpha.

beLGBeam0
{
	cull none
	{
		map gfx/misc/lightning3new.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3new.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam0NoPicMip
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning3newnpm.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3newnpm.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam1
{
	cull none
	{
		map gfx/misc/lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam1NoPicMip
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning3npm.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3npm.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam2
{
	cull none
	{
		map gfx/misc/shaft2.jpg
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcmod scale  0.2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/shaft2.jpg
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -0.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam3
{
	cull none
	nopicmip
	nomipmaps
	{
		map gfx/misc/shaftBE.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/shaftBE.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam4
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning0.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 1.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning0.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 1.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGBeam5
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale 1.5 1
		tcMod scroll -1.8 0
	}
	{
		map gfx/misc/lightning2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale -1.5 -1
		tcMod scroll -4 0
	}
}

beLGBeam6
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 7.1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcMod scroll -7.2 0
	}
}

beLGBeam7
{
	nopicmip
	cull disable
	{
		map gfx/misc/lightning4.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale 4 1
		tcMod scroll -4 0
	}
}

beLGBeam8
{
	nopicmip
	cull disable
	{
		map gfx/misc/lightning5.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
	}
}

beLGBeam9
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning6.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
	}
	{
		map gfx/misc/lightning6.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
	}
}

beLGBeam10
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning7.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
	}
	{
		map gfx/misc/lightning7.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
	}
}

beLGBeam11
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning1.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale 1 1
		tcMod scroll -2.5 0
	}
	{
		map gfx/misc/lightning1.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale -1 -1
		tcMod scroll -6 0
	}
}

beLGColor0
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning3new_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3new_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGColor0NoPicMip
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning3new_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3new_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGColor1
{
	nopicmip
	cull none
	{
		map gfx/misc/enm_lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scroll -5 0
		rgbGen vertex
	}
	{
		map gfx/misc/enm_lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scroll -7.2 0
		rgbGen vertex
	}
}

beLGColor1NoPicMip
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/lightning3_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/lightning3_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGColor2
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/shaft2_alpha.jpg
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  0.2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/shaft2_alpha.jpg
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  -0.3 -1
		tcMod scroll -7.2 0
	}
}

beLGColor3
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/shaftBE_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen vertex
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/shaftBE_alpha.tga
		blendFunc blend
		alphaGen entity
		rgbgen wave sin 1 0.8 0 8.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
}

beLGColor4
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/enm_lightning0.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.5 0 1.1
		tcmod scale  2 1
		tcMod scroll -5 0
	}
	{
		map gfx/misc/enm_lightning0.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.8 0 1.1
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
	}
	{
		clampMap gfx/misc/enm_lightning0_2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen entity
		tcMod transform 2 0 0 2 0 -0.5
		tcMod scroll -5 0
	}
	{
		clampMap gfx/misc/enm_lightning0_2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen entity
		tcMod transform -1.3 0 0 -2 0 1.5
		tcMod scroll -7.2 0
	}
}

beLGColor5
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/enm_lightning2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale 1.5 1
		tcMod scroll -1.8 0
		rgbGen vertex
	}
	{
		map gfx/misc/enm_lightning2.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale -1.5 -1
		tcMod scroll -4 0
		rgbGen vertex
	}
}

beLGColor6
{
	nopicmip
	cull none
	{
		map gfx/misc/enm_lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scroll -5 0
		rgbGen vertex
	}
	{
		map gfx/misc/enm_lightning3.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scroll -7.2 0
		rgbGen vertex
	}
}

beLGColor7
{
	nopicmip
	cull disable
	{
		map gfx/misc/enm_lightning4.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcMod scale 4 1
		tcMod scroll -4 0
		rgbGen vertex
	}
}

beLGColor8
{
	nopicmip
	cull disable
	{
		map gfx/misc/enm_lightning5.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
		rgbGen vertex
	}
}

beLGColor9
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/enm_lightning6.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
		rgbGen vertex
	}
	{
		map gfx/misc/enm_lightning6.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
		rgbGen vertex
	}
}

beLGColor10
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/enm_lightning7.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
		rgbGen vertex
	}
	{
		map gfx/misc/enm_lightning7.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		rgbgen wave sin 1 0.1 0 3
		rgbGen vertex
	}
}

beLGColor11
{
	nopicmip
	nomipmaps
	cull none
	{
		map gfx/misc/enm_lightning1.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcmod scale  2 1
		tcMod scroll -5 0
		rgbGen vertex
	}
	{
		map gfx/misc/enm_lightning1.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		alphaGen entity
		tcmod scale  -1.3 -1
		tcMod scroll -7.2 0
		rgbGen vertex
	}
}
