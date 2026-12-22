/*
===========================================================================
be_crosshair_px.h - the custom crosshair (ch_customCrosshair) as a list of
rectangles

Not a sprite: four lines and an optional center square, each a filled
rectangle of screen pixels, with an optional outline around the lines and
another one around the dot, each of a thickness of its own. cgame draws the
list in the game (cg_crosshair_px.c), the menu in the crosshair preview
(beui_crosshair.c).

Sizes are set in units. One unit is a pixel of a 1920 pixels wide screen, so
the crosshair keeps its size on other resolutions and with r_ext_supersample,
where the mod works in the larger render size.

The lines cover whole pixels: a line of odd thickness covers the pixel row of
the center, a line of even thickness lies on the boundary between two pixel
rows. Edges off the pixel grid would be drawn half-bright with multisampling,
so there are none. The dot is a pass of its own, so it can have its own
opacity.

ch_crosshair45 turns the cross into an X. Its lines are cut into rows one
pixel high, and a pixel is drawn when its middle lies in the line, the rule
the renderer follows too. Nothing is smoothed here: r_ext_multisample and
r_ext_supersample smooth the X as they do the rest of the scene.

ch_customCrosshairShape picks the shape. Lines (0) are the cross or the X.
A circle (1) is a ring as thick as the lines, the length is its radius; the
gap is the empty space between the ends of the arcs, four of them with the
gaps on the diagonals, a whole ring without a gap. A square (2) is four
corners as thick as the lines, the length is the distance from the center to
its sides; the gap is the empty middle of each side, a closed square without
a gap. ch_crosshair45 turns the gaps of the circle to the middle lines and
the square into a diamond, its length the distance from the center to the
corners. The outline goes around the whole ring, inside and out, and around
the ends of the arcs; it covers every pixel of the lines.

Rect list after the builder of ioquakezero, code/qcommon/crosshair.h.
===========================================================================
*/

#ifndef BE_CROSSHAIR_PX_H
#define BE_CROSSHAIR_PX_H

/* sqrt and floor come through q_shared.h: math.h, or bg_lib.h in a QVM */

/* the screen width the sizes are set for */
#define BE_XHAIR_REFERENCE   1920.0f
/* rows a line of an X is cut into at most; longer lines get rows more than one pixel high */
#define BE_XHAIR_MAX_STRIPS  128
/* rectangles per pass: a line of an X needs one per row, a cross with a dot five; a circle
   keeps to it with rows and columns of more than one pixel when it is large */
#define BE_XHAIR_MAX_RECTS   (4 * BE_XHAIR_MAX_STRIPS + 5)

#define BE_XHAIR_CROSS       0
#define BE_XHAIR_X           1
#define BE_XHAIR_CIRCLE      2
#define BE_XHAIR_SQUARE      3

/* ch_customCrosshairShape */
#define BE_XHAIR_SHAPE_LINES    0
#define BE_XHAIR_SHAPE_CIRCLE   1
#define BE_XHAIR_SHAPE_SQUARE   2

/* the passes, drawn in this order */
enum
{
	BE_XHAIR_OUTLINE,       /* the lines grown by the thickness of their outline */
	BE_XHAIR_DOT_OUTLINE,   /* the dot grown by the thickness of its outline */
	BE_XHAIR_LINES,         /* the lines */
	BE_XHAIR_DOT,           /* the center dot */
	BE_XHAIR_PASSES
};

typedef struct
{
	int         shape;       /* BE_XHAIR_CROSS, BE_XHAIR_X, BE_XHAIR_CIRCLE or BE_XHAIR_SQUARE */
	float       thickness;   /* of the lines, units */
	float       gap;         /* units: lines, empty space between the center and the lines; circle, between the ends of the arcs; square, in the middle of the sides */
	float       length;      /* units: of the lines; the radius of the circle; from the center to the sides of the square; 0 - no lines */
	int         dot;         /* center dot */
	float       dotSize;     /* of the center dot, units; 0 - as thick as the lines */
	float       outline;     /* thickness of the outline of the lines, units; 0 - no outline */
	float       dotOutline;  /* thickness of the outline of the dot, units; 0 - no outline */
	int         turn;        /* ch_crosshair45: the gaps of a circle on the middle lines, a square into a diamond */
} beXhairStyle_t;

typedef struct
{
	int         count[BE_XHAIR_PASSES];
	float       rect[BE_XHAIR_PASSES][BE_XHAIR_MAX_RECTS][4];   /* x, y, w, h in pixels */
} beXhairGeom_t;

static int BE_XhairRound(float v)
{
	return (int)floor(v + 0.5f);
}

/* a size in units as whole pixels; at least one pixel while it is set */
static float BE_XhairPixels(float v, float unit)
{
	float p;

	if (v <= 0.0f)
	{
		return 0.0f;
	}
	p = (float)BE_XhairRound(v * unit);
	return p < 1.0f ? 1.0f : p;
}

static void BE_XhairPush(beXhairGeom_t* geom, int pass, float x, float y, float w, float h)
{
	float* r;

	if (w <= 0.0f || h <= 0.0f || geom->count[pass] >= BE_XHAIR_MAX_RECTS)
	{
		return;
	}
	r = geom->rect[pass][geom->count[pass]++];
	r[0] = x;
	r[1] = y;
	r[2] = w;
	r[3] = h;
}

/* four lines of a cross around cx, cy: each starts gap from the center */
static void BE_XhairCross(beXhairGeom_t* geom, int pass, float cx, float cy, float thickness, float gap, float length)
{
	float half = thickness * 0.5f;
	float end = gap + length;

	BE_XhairPush(geom, pass, cx - half, cy - end, thickness, length);   /* top */
	BE_XhairPush(geom, pass, cx - half, cy + gap, thickness, length);   /* bottom */
	BE_XhairPush(geom, pass, cx - end, cy - half, length, thickness);   /* left */
	BE_XhairPush(geom, pass, cx + gap, cy - half, length, thickness);   /* right */
}

static void BE_XhairDot(beXhairGeom_t* geom, int pass, float cx, float cy, float size)
{
	BE_XhairPush(geom, pass, cx - size * 0.5f, cy - size * 0.5f, size, size);
}

/*
A line at 45 degrees from (ax, ay) to (bx, by) around cx, cy, with the given
thickness, as rows of whole pixels. A row takes the pixels whose middles lie
between the two sides of the line; the first and the last row are those whose
middle the line reaches. One rectangle for a row.
=================
*/
static void BE_XhairLine(beXhairGeom_t* geom, int pass, float cx, float cy, float ax, float ay, float bx, float by, float thickness)
{
	float dx = bx - ax;
	float dy = by - ay;
	float x0 = cx + ax;
	float y0 = cy + ay;
	float x1 = cx + bx;
	float y1 = cy + by;
	float slope = ((dx < 0.0f) != (dy < 0.0f)) ? -1.0f : 1.0f;
	float forward = (dx >= 0.0f) ? 1.0f : -1.0f;
	float half = thickness * 0.70710678f;
	float reach = thickness * 0.35355339f;
	float minY = cy + ((ay < by) ? ay : by) - reach;
	float maxY = cy + ((ay < by) ? by : ay) + reach;
	float step = 1.0f;
	float row;
	int first, last;

	if (thickness <= 0.0f || dx * dx + dy * dy < 0.0001f)
	{
		return;
	}
	if (maxY - minY > step * BE_XHAIR_MAX_STRIPS)
	{
		step = (maxY - minY) / BE_XHAIR_MAX_STRIPS;
	}

	for (row = (float)floor(minY - 0.5f) + 1.0f; row + step * 0.5f <= maxY + 0.001f; row += step)
	{
		float mid = row + step * 0.5f;
		float middle = x0 + (mid - y0) * slope;
		float l = middle - half;
		float h = middle + half;

		/* the ends of the line are cut across it: in a row they take
		   the pixels from one side of it */
		if (forward > 0.0f)
		{
			if (x0 - (mid - y0) * slope > l)
			{
				l = x0 - (mid - y0) * slope;
			}
			if (x1 - (mid - y1) * slope < h)
			{
				h = x1 - (mid - y1) * slope;
			}
		}
		else
		{
			if (x1 - (mid - y1) * slope > l)
			{
				l = x1 - (mid - y1) * slope;
			}
			if (x0 - (mid - y0) * slope < h)
			{
				h = x0 - (mid - y0) * slope;
			}
		}
		first = (int)floor(l - 0.5f) + 1;
		last = (int)floor(h - 0.5f) + 1;
		BE_XhairPush(geom, pass, (float)first, row, (float)(last - first), step);
	}
}

/* four lines of an X around cx, cy, each as long as a line of the cross */
static void BE_XhairX(beXhairGeom_t* geom, int pass, float cx, float cy, float thickness, float gap, float length)
{
	float a = gap * 0.70710678f;
	float b = (gap + length) * 0.70710678f;

	BE_XhairLine(geom, pass, cx, cy, a, a, b, b, thickness);
	BE_XhairLine(geom, pass, cx, cy, -a, a, -b, b, thickness);
	BE_XhairLine(geom, pass, cx, cy, a, -a, b, -b, thickness);
	BE_XhairLine(geom, pass, cx, cy, -a, -a, -b, -b, thickness);
}

/*
A ring around cx, cy, a point in the middle of a pixel, between the inner
radius ri and the outer radius ro (pixels), as whole pixels. Where the ring
is flatter than the diagonals (as far from the center as from the vertical
middle line, or farther) it is made of rows of the height step, where it is
steeper of columns of the width step; a pixel belongs to one of them, so
none is drawn twice. A pixel is drawn when its middle lies in the ring, the
rule the outline follows too: drawn from a ring that reaches beyond this one
on every side, it covers this one completely.

k is the tangent of half the angle of an arc: 1 for a whole ring, less for
four arcs with their gaps on the diagonals. ends moves the ends of the arcs
out of the arcs (the outline); the ends of this ring lie inside by then.
inner and innerEnds do the same for a ring turned by 45 degrees, whose arcs
lie around the diagonals and whose gaps are on the middle lines: the ends
of the arcs then cut the runs on the side of the middle line, where a run
starts at a * inner - innerEnds instead of at the inner circle.
=================
*/
static void BE_XhairRing(beXhairGeom_t* geom, int pass, float cx, float cy, float ri, float ro, float k, float ends, float inner, float innerEnds)
{
	float px = (float)floor(cx);         /* the pixel of the center */
	float py = (float)floor(cy);
	float kk = 1.0f + k * k;
	float a0;                            /* the first row and column with pixels: where the inner circle meets the end of an arc */
	float over;                          /* the rows and columns that pass over the hole: one rectangle on a side */
	float side;                          /* the others: two on a side */
	float reach;                         /* from the diagonal that cuts the hole to the outside: the rows of a ring with two runs on a side */
	float step = 1.0f;
	float a, half, lo, hi, w;
	int first, last, s;

	/* the inner circle meets the end of an arc (a * k + ends) where they have
	   the same height; nearer to the middle a row is cut by a diagonal first */
	if (ends * ends >= kk * ri * ri)
	{
		a0 = 0.0f;
	}
	else
	{
		a0 = (sqrt(kk * ri * ri - ends * ends) - ends * k) / kk;
	}
	if (a0 < ri * 0.70710678f)
	{
		a0 = ri * 0.70710678f;
	}
	over = ro - ri;
	side = ri - a0;
	reach = ro - ri * 0.70710678f;

	/* a large ring would not fit the list: rows and columns of three, five ... pixels */
	while (4.0f * (2.0f * (side / step + 1.0f) + over / step + 1.0f) > (float)BE_XHAIR_MAX_RECTS ||
	       8.0f * (reach / step + 1.0f) > (float)BE_XHAIR_MAX_RECTS)
	{
		step += 2.0f;
	}

	/* rows: the ring above and below the middle, where it is flat */
	for (a = step; a < ro; a += step)
	{
		half = sqrt(ro * ro - a * a);
		lo = a < ri ? sqrt(ri * ri - a * a) : 0.0f;   /* 0 where the row passes over the hole */
		if (a * inner - innerEnds > lo)
		{
			lo = a * inner - innerEnds;   /* the end of an arc towards the middle line */
		}
		hi = a * k + ends;
		if (hi > half)
		{
			hi = half;
		}
		if (hi > a)
		{
			hi = a;             /* the diagonal belongs to the rows */
		}
		if (hi <= lo)
		{
			continue;
		}
		first = (int)floor(lo) + 1;        /* the middles beyond lo ... */
		last = (int)floor(hi) + 1;         /* ... up to hi, both sides of the middle */
		w = (float)(last - first);
		if (lo > 0.0f && w <= 0.0f)
		{
			continue;
		}
		for (s = 0; s < 2; s++)
		{
			float top = cy + (s ? a : -a) - step * 0.5f;

			if (lo > 0.0f)
			{
				BE_XhairPush(geom, pass, px + (float)first, top, w, step);
				BE_XhairPush(geom, pass, px - (float)last + 1.0f, top, w, step);
			}
			else
			{
				/* through the middle: the mirror of the last pixel, the last one, and the pixel of the middle line */
				BE_XhairPush(geom, pass, px - (float)last + 1.0f, top, 2.0f * w + 1.0f, step);
			}
		}
	}

	/* columns: the ring left and right of the middle, where it is steep */
	for (a = step; a < ro; a += step)
	{
		half = sqrt(ro * ro - a * a);
		lo = a < ri ? sqrt(ri * ri - a * a) : 0.0f;
		if (a * inner - innerEnds > lo)
		{
			lo = a * inner - innerEnds;
		}
		hi = a * k + ends;
		if (hi > half)
		{
			hi = half;
		}
		if (hi > a)
		{
			hi = a;             /* the diagonal belongs to the rows: the column stops short of it */
		}
		if (hi <= lo)
		{
			continue;
		}
		for (s = 0; s < 2; s++)
		{
			float left = cx + (s ? a : -a) - step * 0.5f;

			if (lo > 0.0f)
			{
				/* the middles beyond lo up to hi as in a row, and the same below the middle;
				   hi is a diagonal here at most, and that belongs to the rows */
				first = (int)floor(lo) + 1;
				last = (hi < a) ? (int)floor(hi) + 1 : (int)a;
				w = (float)(last - first);
				if (w <= 0.0f)
				{
					continue;
				}
				BE_XhairPush(geom, pass, left, py + (float)first, step, w);
				BE_XhairPush(geom, pass, left, py - (float)last + 1.0f, step, w);
			}
			else
			{
				/* through the middle: the middles from -first to first, first as far as hi
				   goes in whole pixels, one less when hi is a diagonal */
				first = (int)floor(hi);
				if (hi >= a)
				{
					first--;
				}
				if (first < 0)
				{
					continue;
				}
				BE_XhairPush(geom, pass, left, py - (float)first, step, (float)(2 * first + 1));
			}
		}
	}
}

/*
The ring of the radius (pixels) as thick as the lines, whole or with four
gaps of the width gap (pixels), and its outline of the thickness outline
(pixels): around the ring inside and out, and around the ends of the arcs,
which lie gap apart before the outline moves them. The gaps lie on the
diagonals, or on the middle lines with turn (a ring turned by 45 degrees).
=================
*/
static void BE_XhairCircle(beXhairGeom_t* geom, float cx, float cy, float radius, float thickness, float gap, float outline, int turn)
{
	float half = gap * 0.5f;
	float inner = radius - thickness * 0.5f;
	float h, k, ends, lines;

	if (gap >= radius * 1.41421356f)
	{
		return;     /* the gaps leave no arc */
	}
	/* Half the angle of an arc, its ends gap apart on the ring: with the half
	   chord `half` and h = sqrt(radius^2 - half^2), the height of the chord's
	   middle over the center of the ring,
	     tan of it = (h - half) / (h + half),        the arcs around the middle lines
	     tan of 45 degrees without it = half / h,    the arcs around the diagonals
	   The outline moves the end of an arc by its thickness: in a row that is
	   the thickness over cos of the half angle, (h + half) / (radius * sqrt 2),
	   or over sin of 45 degrees and the half angle, h / radius. */
	h = sqrt(radius * radius - half * half);
	k = (h - half) / (h + half);
	if (inner < 0.0f)
	{
		inner = 0.0f;
	}
	lines = (float)geom->count[BE_XHAIR_LINES];
	if (turn)
	{
		BE_XhairRing(geom, BE_XHAIR_LINES, cx, cy, inner, radius + thickness * 0.5f, 1.0f, 0.0f, half / h, 0.0f);
		if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > lines)
		{
			BE_XhairRing(geom, BE_XHAIR_OUTLINE, cx, cy, inner > outline ? inner - outline : 0.0f, radius + thickness * 0.5f + outline,
			             1.0f, 0.0f, half / h, outline * radius / h);
		}
	}
	else
	{
		ends = outline * radius * 1.41421356f / (h + half);
		BE_XhairRing(geom, BE_XHAIR_LINES, cx, cy, inner, radius + thickness * 0.5f, k, 0.0f, 0.0f, 0.0f);
		if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > lines)
		{
			BE_XhairRing(geom, BE_XHAIR_OUTLINE, cx, cy, inner > outline ? inner - outline : 0.0f, radius + thickness * 0.5f + outline,
			             k, ends, 0.0f, 0.0f);
		}
	}
}

/*
A square turned by 45 degrees around cx, cy, a point in the middle of a
pixel: four sides of the thickness t (pixels) between corners length
(pixels) from the center on the middle lines, the corners cut along the
middle lines, and a gap g (pixels) wide in the middle of each side, cut
across the side. o grows the square on all four sides (the outline): the
sides widen by o on both sides of the lines, so the corners move on along
the middle lines, and the gap narrows. A pixel is drawn when its middle lies
in a side. Of the pixels on the middle lines the side on the right of the
vertical one and below the horizontal one takes those on the line, so no
pixel is drawn twice.
=================
*/
static void BE_XhairDiamond(beXhairGeom_t* geom, int pass, float cx, float cy, float length, float t, float g, float o)
{
	float px = (float)floor(cx);         /* the pixel of the center */
	float py = (float)floor(cy);
	float half = (t + 2.0f * o) * 0.70710678f;      /* half the width of a side in a row: the lines and the outline on both sides */
	float gap = (g > 2.0f * o ? g - 2.0f * o : 0.0f) * 0.70710678f;   /* half the gap in a row, its ends moved out by the outline */
	float step = 1.0f;
	float u;
	int sx, sy, first, last, cut;

	/* a large diamond would not fit the list: rows of three, five ... pixels. A
	   side has a piece towards each of its corners in most of its rows, up to
	   length + half of them, the piece towards the corner above or below as far as
	   half of (length + 3 * half - gap) from the middle line, the other as far as
	   half of (length + half - gap) */
	while (4.0f * ((length + 2.0f * half + 2.0f) / step + 1.0f) > (float)BE_XHAIR_MAX_RECTS)
	{
		step += 2.0f;
	}

	for (sx = -1; sx <= 1; sx += 2)
	{
		for (sy = -1; sy <= 1; sy += 2)
		{
			/* the rows of the side from the horizontal middle line up to its corner, each taken at its middle u:
			   the side on the right of the vertical middle line takes the pixels on that line */
			for (u = (sy > 0 ? step - 1.0f : step + 1.0f) * 0.5f; u <= length + half; u += step)
			{
				float top = py + sy * u - (step - 1.0f) * 0.5f;
				int from = sx > 0 ? 0 : 1;

				/* the side runs from length - u - half to length + half - u across the row */
				first = (int)floor(length - u - half) + 1;
				if (first < from)
				{
					first = from;
				}
				last = (int)floor(length - u + half);
				if (last < first)
				{
					continue;
				}
				/* the gap runs from u - gap to u + gap across the row: one piece up to it, towards the
				   corner above or below, one past it, towards the corner left or right */
				cut = (int)floor(u - gap);
				if (cut >= first)
				{
					if (cut > last)
					{
						cut = last;
					}
					BE_XhairPush(geom, pass, px + (sx > 0 ? (float)first : -(float)cut), top, (float)(cut - first + 1), step);
				}
				cut = (int)floor(u + gap) + 1;
				if (cut <= last)
				{
					if (cut < first)
					{
						cut = first;
					}
					BE_XhairPush(geom, pass, px + (sx > 0 ? (float)cut : -(float)last), top, (float)(last - cut + 1), step);
				}
			}
		}
	}
}

/* a rectangle from the offsets xa to xb and ya to yb around cx, cy, in either order */
static void BE_XhairQuad(beXhairGeom_t* geom, int pass, float cx, float cy, float xa, float xb, float ya, float yb)
{
	BE_XhairPush(geom, pass, cx + (xa < xb ? xa : xb), cy + (ya < yb ? ya : yb), xa < xb ? xb - xa : xa - xb, ya < yb ? yb - ya : ya - yb);
}

/*
Four corners of a square around cx, cy: the sides lie h (pixels) from the
center and are t thick, and each has a gap g (pixels) wide in its middle. o
grows the corners on all four sides, beyond the ends of the sides too (the
outline). No pixel is drawn twice: a vertical side stops at the horizontal
one, and the ends of the sides stay on their side of the middle, where with
lines of odd thickness the side on the right and below takes the pixel of
the middle.
=================
*/
static void BE_XhairSquare(beXhairGeom_t* geom, int pass, float cx, float cy, float h, float t, float g, float o)
{
	float out = h + t * 0.5f + o;    /* the outer edge of the sides */
	float in = h - t * 0.5f - o;     /* the inner edge */
	float end = g * 0.5f - o;        /* the end of a side, at the gap */
	float len = out - end;           /* of a horizontal side: from the gap past the corner */
	float leg;                       /* of a vertical side: from the gap to the horizontal side */
	float across;                    /* where a horizontal side starts across: at its inner edge, or at the gap when the gap reaches the corner */
	int middle = ((int)t & 1) != 0;  /* the center is the middle of a pixel: an end at the center is half a pixel off */
	int sx, sy;

	if (end < 0.0f)
	{
		end = 0.0f;
	}
	if (len <= 0.0f)
	{
		return;
	}
	leg = in - end;
	across = in > end ? in : end;
	for (sy = -1; sy <= 1; sy += 2)
	{
		for (sx = -1; sx <= 1; sx += 2)
		{
			float ex = (end <= 0.0f && middle) ? (sx > 0 ? -0.5f : 0.5f) : end;      /* the end of the side towards the middle, on the left or the right */
			float ey = (end <= 0.0f && middle) ? (sy > 0 ? -0.5f : 0.5f) : end;      /* the same, above or below */
			float ay = (across <= 0.0f && middle) ? (sy > 0 ? -0.5f : 0.5f) : across;

			BE_XhairQuad(geom, pass, cx, cy, sx * ex, sx * out, sy * ay, sy * out);
			if (leg > 0.0f)
			{
				BE_XhairQuad(geom, pass, cx, cy, sx * in, sx * out, sy * ey, sy * in);
			}
		}
	}
}

/*
The shape of the style: ch_customCrosshairShape, and ch_crosshair45 for lines.
=================
*/
static int BE_XhairShape(int shape, int r45)
{
	if (shape == BE_XHAIR_SHAPE_CIRCLE)
	{
		return BE_XHAIR_CIRCLE;
	}
	if (shape == BE_XHAIR_SHAPE_SQUARE)
	{
		return BE_XHAIR_SQUARE;
	}
	return r45 ? BE_XHAIR_X : BE_XHAIR_CROSS;
}

/*
The crosshair of the style around the screen point cx, cy (pixels) in rect
lists, one per pass. unit is the size of one unit in pixels.
=================
*/
static void BE_XhairBuild(const beXhairStyle_t* style, float unit, float cx, float cy, beXhairGeom_t* geom)
{
	float thickness, dot, gap, length, outline, dotOutline;
	int lines;       /* rectangles of the lines before a shape was added */
	int onPixel;     /* the center lies in the middle of a pixel, not on a boundary */
	int i;

	for (i = 0; i < BE_XHAIR_PASSES; i++)
	{
		geom->count[i] = 0;
	}
	if (unit <= 0.0f)
	{
		return;
	}

	thickness = BE_XhairPixels(style->thickness, unit);
	length = BE_XhairPixels(style->length, unit);
	outline = style->outline > 0.0f ? BE_XhairPixels(style->outline, unit) : 0.0f;
	dotOutline = style->dotOutline > 0.0f ? BE_XhairPixels(style->dotOutline, unit) : 0.0f;
	gap = style->gap > 0.0f ? (float)BE_XhairRound(style->gap * unit) : 0.0f;

	dot = style->dotSize > 0.0f ? BE_XhairPixels(style->dotSize, unit) : thickness;

	/* an X, a circle and a diamond lie in the middle of a pixel, like a line
	   of odd thickness; the dot is made to share that center */
	onPixel = (style->shape == BE_XHAIR_X || style->shape == BE_XHAIR_CIRCLE || ((int)thickness & 1) != 0 ||
	           (style->shape == BE_XHAIR_SQUARE && style->turn != 0));
	if (onPixel)
	{
		cx = (float)floor(cx) + 0.5f;
		cy = (float)floor(cy) + 0.5f;
	}
	else
	{
		cx = (float)floor(cx);
		cy = (float)floor(cy);
	}
	if (dot > 0.0f && (((int)dot & 1) != 0) != onPixel)
	{
		dot += 1.0f;
	}

	if (style->shape == BE_XHAIR_CIRCLE)
	{
		if (style->gap > 0.0f && gap < 1.0f)
		{
			gap = 1.0f;
		}
		if (style->length > 0.0f)
		{
			BE_XhairCircle(geom, cx, cy, length, thickness, gap, outline, style->turn);
		}
	}
	else if (style->shape == BE_XHAIR_SQUARE)
	{
		if (style->turn)
		{
			/* a diamond: four sides at 45 degrees, in rows of pixels */
			if (style->gap > 0.0f && gap < 1.0f)
			{
				gap = 1.0f;
			}
			if (style->length > 0.0f)
			{
				/* no lines (the gap took the sides): no outline either */
				lines = geom->count[BE_XHAIR_LINES];
				BE_XhairDiamond(geom, BE_XHAIR_LINES, cx, cy, length, thickness, gap, 0.0f);
				if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > lines)
				{
					BE_XhairDiamond(geom, BE_XHAIR_OUTLINE, cx, cy, length, thickness, gap, outline);
				}
			}
		}
		else
		{
			/* the ends of the sides lie on the pixel grid: half a gap is a whole
			   number of pixels from the center, or half of one */
			if (style->gap > 0.0f)
			{
				if (gap < 1.0f)
				{
					gap = 1.0f;
				}
				if ((((int)gap & 1) != 0) != onPixel)
				{
					gap += 1.0f;
				}
			}
			if (style->length > 0.0f)
			{
				/* no lines (the gap took the sides): no outline either */
				lines = geom->count[BE_XHAIR_LINES];
				BE_XhairSquare(geom, BE_XHAIR_LINES, cx, cy, length, thickness, gap, 0.0f);
				if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > lines)
				{
					BE_XhairSquare(geom, BE_XHAIR_OUTLINE, cx, cy, length, thickness, gap, outline);
				}
			}
		}
	}
	else if (style->shape == BE_XHAIR_X)
	{
		if (style->length > 0.0f)
		{
			if (outline > 0.0f)
			{
				BE_XhairX(geom, BE_XHAIR_OUTLINE, cx, cy, thickness + 2.0f * outline, gap - outline, length + 2.0f * outline);
			}
			BE_XhairX(geom, BE_XHAIR_LINES, cx, cy, thickness, gap, length);
		}
	}
	else
	{
		if (((int)thickness & 1) != 0)
		{
			/* the lines cover the pixel of the center: whole pixels stay free between them and it */
			gap = gap > 0.0f ? gap + 0.5f : -0.5f;
		}
		/* no lines: their outline has nothing to grow */
		if (outline > 0.0f && style->length > 0.0f)
		{
			BE_XhairCross(geom, BE_XHAIR_OUTLINE, cx, cy, thickness + 2.0f * outline, gap - outline, length + 2.0f * outline);
		}
		BE_XhairCross(geom, BE_XHAIR_LINES, cx, cy, thickness, gap, length);
	}

	if (style->dot && dot > 0.0f)
	{
		if (dotOutline > 0.0f)
		{
			BE_XhairDot(geom, BE_XHAIR_DOT_OUTLINE, cx, cy, dot + 2.0f * dotOutline);
		}
		BE_XhairDot(geom, BE_XHAIR_DOT, cx, cy, dot);
	}
}

#endif
