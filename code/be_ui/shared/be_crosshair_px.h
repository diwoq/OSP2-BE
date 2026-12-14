/*
===========================================================================
be_crosshair_px.h - the custom crosshair (ch_customCrosshair) as a list of
rectangles

Not a sprite: four lines and an optional center square, each a filled
rectangle of screen pixels, with an outline around the lines and another
one around the dot, each of a thickness of its own. cgame draws the list
in the game (cg_crosshair_px.c), the menu in the crosshair preview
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

The outline is a frame: everything the lines grown by the thickness of the
outline cover besides the lines themselves, inside them, outside them and
beyond their ends; the same for the dot. Nothing of it lies under the lines,
so lines made transparent leave the frame alone. No pixel is drawn twice in
a pass: where the lines of an X cross near the middle every frame is cut by
all the lines, the frame of the dot is cut by the lines and by the frame of
the lines where they reach into it, and the frame of the lines keeps clear
of the dot. A frame that would not fit the list is drawn in rows of three,
five ... pixels until it does. BE_XhairBuildSolid keeps the outline as it
was before, solid under the lines; the tests take it as what the frame with
the lines has to cover.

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
/* rectangles per pass: an X with a frame around each of its lines is the most, two for every
   row of a line, and some more where the lines cut one another's frame near the middle */
#define BE_XHAIR_MAX_RECTS   (8 * BE_XHAIR_MAX_STRIPS + 128)
/* rectangles that cut one rectangle of the frame of the cross, of the square or of the dot */
#define BE_XHAIR_MAX_CUTS    16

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
	BE_XHAIR_OUTLINE,       /* the frame around the lines: the lines grown by the thickness of their outline, without the lines */
	BE_XHAIR_DOT_OUTLINE,   /* the frame around the dot */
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
	int         full;        /* a rectangle was left out: the list of its pass was full */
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

	if (w <= 0.0f || h <= 0.0f)
	{
		return;
	}
	if (geom->count[pass] >= BE_XHAIR_MAX_RECTS)
	{
		geom->full = 1;
		return;
	}
	r = geom->rect[pass][geom->count[pass]++];
	r[0] = x;
	r[1] = y;
	r[2] = w;
	r[3] = h;
}

/* a rectangle as x, y, w, h from its offsets xa to xb and ya to yb around cx, cy, in either order */
static void BE_XhairRect(float* r, float cx, float cy, float xa, float xb, float ya, float yb)
{
	r[0] = cx + (xa < xb ? xa : xb);
	r[1] = cy + (ya < yb ? ya : yb);
	r[2] = xa < xb ? xb - xa : xa - xb;
	r[3] = ya < yb ? yb - ya : ya - yb;
}

static void BE_XhairPushRect(beXhairGeom_t* geom, int pass, const float* r)
{
	BE_XhairPush(geom, pass, r[0], r[1], r[2], r[3]);
}

/* the four lines of a cross around cx, cy: each starts gap from the center */
static void BE_XhairCrossRects(float rect[4][4], float cx, float cy, float thickness, float gap, float length)
{
	float half = thickness * 0.5f;
	float end = gap + length;

	BE_XhairRect(rect[0], cx, cy, -half, half, -end, -gap);   /* top */
	BE_XhairRect(rect[1], cx, cy, -half, half, gap, end);      /* bottom */
	BE_XhairRect(rect[2], cx, cy, -end, -gap, -half, half);   /* left */
	BE_XhairRect(rect[3], cx, cy, gap, end, -half, half);      /* right */
}

static void BE_XhairCross(beXhairGeom_t* geom, int pass, float cx, float cy, float thickness, float gap, float length)
{
	float rect[4][4];
	int i;

	BE_XhairCrossRects(rect, cx, cy, thickness, gap, length);
	for (i = 0; i < 4; i++)
	{
		BE_XhairPushRect(geom, pass, rect[i]);
	}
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
The offsets of [first, last) that lie in none of the cuts, each a [first,
last) too, in piece: at most n + 1 of them. A cut may lie before the start
of the run or past its end. The cuts are sorted in place.
=================
*/
static int BE_XhairSpan(int first, int last, int (*cut)[2], int n, int (*piece)[2])
{
	int i, j, m = 0;
	int from = first;
	int cf, cl;

	for (i = 1; i < n; i++)
	{
		cf = cut[i][0];
		cl = cut[i][1];
		for (j = i; j > 0 && cut[j - 1][0] > cf; j--)
		{
			cut[j][0] = cut[j - 1][0];
			cut[j][1] = cut[j - 1][1];
		}
		cut[j][0] = cf;
		cut[j][1] = cl;
	}
	for (i = 0; i < n; i++)
	{
		if (cut[i][0] >= last)
		{
			break;      /* the cuts from this one on lie beyond the run */
		}
		if (cut[i][0] > from)
		{
			piece[m][0] = from;
			piece[m][1] = cut[i][0];
			m++;
		}
		if (cut[i][1] > from)
		{
			from = cut[i][1];
		}
	}
	if (last > from)
	{
		piece[m][0] = from;
		piece[m][1] = last;
		m++;
	}
	return m;
}

/*
The line of the X into the lower right corner, from (a, a) to (b, b) around
the middle of the center pixel, of the thickness t: its run in the row whose
middle lies m below the center, as the line of BE_XhairLine has it there,
in offsets of pixels from the center pixel, whose middle is the 0. None
when the row is beyond what the line reaches. In the row m below the middle
it is the line on the right of the vertical middle line; in the row m above
the middle the line into the upper right corner gives the same run there.
The lines on the left are their mirrors.
=================
*/
static int BE_XhairXRun(float a, float b, float t, float m, int* first, int* last)
{
	float half = t * 0.70710678f;
	float reach = t * 0.35355339f;
	float l, h;

	if (m < a - reach || m > b + reach + 0.001f)
	{
		return 0;
	}
	l = m - half;
	h = m + half;
	/* the ends are cut across the line: the cuts through (a, a) and (b, b) */
	if (2.0f * a - m > l)
	{
		l = 2.0f * a - m;
	}
	if (2.0f * b - m < h)
	{
		h = 2.0f * b - m;
	}
	/* the pixels whose middles lie in the run; the one on its start belongs to it, so that the
	   pixel of the center is a line where the lines of an X without a gap meet in its middle */
	*first = (int)ceil(l);
	*last = (int)floor(h) + 1;
	return *last > *first ? 1 : 0;
}

/*
A run of offsets [first, last) on the right of the vertical middle line, in
the row top, and its mirror on the left. The pixel of the middle line, the
offset 0, is its own mirror: it is not drawn twice.
=================
*/
static void BE_XhairXPush(beXhairGeom_t* geom, int pass, float px, int first, int last, float top, float step)
{
	BE_XhairPush(geom, pass, px + (float)first, top, (float)(last - first), step);
	if (first < 1)
	{
		first = 1;
	}
	if (last > first)
	{
		BE_XhairPush(geom, pass, px - (float)last + 1.0f, top, (float)(last - first), step);
	}
}
/*
The run of pixels from first to last joins the runs of a row, kept sorted
and apart: a run it touches or lies over melts into it. Four runs are
joined at most, so the list holds four.
=================
*/
static int BE_XhairJoin(int run[][2], int n, int first, int last)
{
	int i = 0, j;

	if (last <= first)
	{
		return n;
	}
	while (i < n && run[i][1] < first)
	{
		i++;
	}
	while (i < n && run[i][0] <= last)
	{
		if (run[i][0] < first)
		{
			first = run[i][0];
		}
		if (run[i][1] > last)
		{
			last = run[i][1];
		}
		for (j = i; j + 1 < n; j++)
		{
			run[j][0] = run[j + 1][0];
			run[j][1] = run[j + 1][1];
		}
		n--;
	}
	for (j = n; j > i; j--)
	{
		run[j][0] = run[j - 1][0];
		run[j][1] = run[j - 1][1];
	}
	run[i][0] = first;
	run[i][1] = last;
	return n + 1;
}

/*
The X with its lines and the frame of its outline (the thickness o), in
bands of the height step around their middles, the first one around the
center. The outline of a line is the line grown by o on both sides,
starting o earlier and ending o later. Its frame is what it covers beside
the lines.

The bands lie d below and above the middle at once: both hold the same
runs on the right of the vertical middle line, and that half is made
first. The line into the lower right corner gives its run there in the
band below the middle, the line into the upper right corner the same one
in the band above it; the lines on the left are their mirrors. The lines
lie on two diagonals through the center: with lines thick against the gap
the band of a line reaches over the middle into the band on the other
side of it, where it lies over the run that belongs there. That run is
the first one evaluated at the other side of the middle, with its mirror,
and it is joined with the others. The outline gives the runs of the frame
the same way; the lines are cut out of them, and the half band is drawn
with its mirror. So the frame with the lines is the outline of every line
together, and no pixel is drawn twice.
=================
*/
static void BE_XhairXRows(beXhairGeom_t* geom, float cx, float cy, float t, float gap, float length, float o, float step)
{
	float px = (float)floor(cx);         /* the pixel of the center */
	float a = gap * 0.70710678f;         /* the lines start here from the center, in x and in y */
	float b = (gap + length) * 0.70710678f;
	float ao = a - o * 0.70710678f;      /* their outline starts o earlier along the lines ... */
	float bo = b + o * 0.70710678f;      /* ... and ends o later, as far as the lines of a cross grow */
	float big = t + 2.0f * o;            /* the thickness of the outline */
	float d, below, above;
	int line[4][2];                      /* the runs of the lines on the right of the middle line */
	int edge[4][2];                      /* the runs of the outline there */
	int piece[5][2];                     /* a run of the outline without the lines over it: five pieces at most */
	int opf, opl, omf, oml, lpf, lpl, lmf, lml, lines, outline, count;
	int i, j;

	for (d = 0.0f; d <= bo + big * 0.35355339f + 0.001f; d += step)
	{
		below = cy + d - step * 0.5f;   /* the band below the middle: around its middle d */
		above = cy - d - step * 0.5f;   /* the band above it: the same band while d is 0 */

		/* the lines on the right of the middle line, from its pixel on: a run and the part of its mirror that lies there */
		lines = 0;
		if (BE_XhairXRun(a, b, t, d, &lpf, &lpl))
		{
			lines = BE_XhairJoin(line, lines, lpf > 0 ? lpf : 0, lpl);
			lines = BE_XhairJoin(line, lines, 1 - lpl > 0 ? 1 - lpl : 0, 1 - lpf);
		}
		if (BE_XhairXRun(a, b, t, -d, &lmf, &lml))
		{
			lines = BE_XhairJoin(line, lines, lmf > 0 ? lmf : 0, lml);
			lines = BE_XhairJoin(line, lines, 1 - lml > 0 ? 1 - lml : 0, 1 - lmf);
		}
		outline = 0;
		if (BE_XhairXRun(ao, bo, big, d, &opf, &opl))
		{
			outline = BE_XhairJoin(edge, outline, opf > 0 ? opf : 0, opl);
			outline = BE_XhairJoin(edge, outline, 1 - opl > 0 ? 1 - opl : 0, 1 - opf);
		}
		if (BE_XhairXRun(ao, bo, big, -d, &omf, &oml))
		{
			outline = BE_XhairJoin(edge, outline, omf > 0 ? omf : 0, oml);
			outline = BE_XhairJoin(edge, outline, 1 - oml > 0 ? 1 - oml : 0, 1 - omf);
		}

		for (i = 0; i < lines; i++)
		{
			BE_XhairXPush(geom, BE_XHAIR_LINES, px, line[i][0], line[i][1], below, step);
			if (d > 0.0f)
			{
				BE_XhairXPush(geom, BE_XHAIR_LINES, px, line[i][0], line[i][1], above, step);
			}
		}
		for (i = 0; i < outline; i++)
		{
			count = BE_XhairSpan(edge[i][0], edge[i][1], line, lines, piece);
			for (j = 0; j < count; j++)
			{
				BE_XhairXPush(geom, BE_XHAIR_OUTLINE, px, piece[j][0], piece[j][1], below, step);
				if (d > 0.0f)
				{
					BE_XhairXPush(geom, BE_XHAIR_OUTLINE, px, piece[j][0], piece[j][1], above, step);
				}
			}
		}
	}
}

/*
The X with its lines and the frame of its outline (the thickness o). The
bands are one pixel high, or three, five ... when the lines are long, and
coarser still when the list would not hold the frame.
=================
*/
static void BE_XhairXFrame(beXhairGeom_t* geom, float cx, float cy, float t, float gap, float length, float o)
{
	float big = t + 2.0f * o;
	float step = 1.0f;
	int lines = geom->count[BE_XHAIR_LINES];
	int outline = geom->count[BE_XHAIR_OUTLINE];

	/* bands of more than one pixel when the lines with their outline are long */
	while ((gap + length + o) * 0.70710678f + big * 0.35355339f > step * BE_XHAIR_MAX_STRIPS)
	{
		step += 2.0f;
	}
	for (;;)
	{
		geom->count[BE_XHAIR_LINES] = lines;
		geom->count[BE_XHAIR_OUTLINE] = outline;
		geom->full = 0;
		BE_XhairXRows(geom, cx, cy, t, gap, length, o, step);
		if (!geom->full)
		{
			break;
		}
		step += 2.0f;
	}
}

/* a bar in a row (horizontal) or in a column: from the offset coord, the length len, at the offset at across, step thick */
static void BE_XhairBar(beXhairGeom_t* geom, int pass, int horizontal, float b, float at, float step, int coord, int len)
{
	if (horizontal)
	{
		BE_XhairPush(geom, pass, b + (float)coord, at, (float)len, step);
	}
	else
	{
		BE_XhairPush(geom, pass, at, b + (float)coord, step, (float)len);
	}
}

/*
One side of a ring in a row or in a column of the ring, b the pixel of the
middle line it lies along: the run from oF to oL, in offsets from the middle
of that pixel, either side of it at once. through: the run reaches over the
middle, oF is 0 and the run meets its mirror there. With lines (hasL) from
lF to lL the run is drawn as a frame around them: what lies inside the
lines and what lies beyond them, and the middle when the lines leave it
free; without lines the whole run.
=================
*/
static void BE_XhairSide(beXhairGeom_t* geom, int pass, int horizontal, float b, float at, float step, int through, int oF, int oL, int hasL, int lF, int lL)
{
	if (!hasL)
	{
		if (through)
		{
			BE_XhairBar(geom, pass, horizontal, b, at, step, -oL + 1, 2 * oL - 1);
		}
		else
		{
			BE_XhairBar(geom, pass, horizontal, b, at, step, oF, oL - oF);
			BE_XhairBar(geom, pass, horizontal, b, at, step, -oL + 1, oL - oF);
		}
		return;
	}
	/* inside the lines: from the middle up to them, or from the inner edge of the outline up to them */
	if (lF > 0)
	{
		if (through)
		{
			BE_XhairBar(geom, pass, horizontal, b, at, step, -lF + 1, 2 * lF - 1);
		}
		else if (oF < lF)
		{
			BE_XhairBar(geom, pass, horizontal, b, at, step, oF, lF - oF);
			BE_XhairBar(geom, pass, horizontal, b, at, step, -lF + 1, lF - oF);
		}
	}
	/* beyond the lines: from their end up to the end of the outline */
	if (oL > lL)
	{
		BE_XhairBar(geom, pass, horizontal, b, at, step, lL, oL - lL);
		BE_XhairBar(geom, pass, horizontal, b, at, step, -oL + 1, oL - lL);
	}
}

/*
A ring around cx, cy, a point in the middle of a pixel, between the inner
radius ri and the outer radius ro (pixels), as whole pixels. Where the ring
is flatter than the diagonals (as far from the center as from the vertical
middle line, or farther) it is made of rows of the height step, where it is
steeper of columns of the width step; a pixel belongs to one of them, so
none is drawn twice. A pixel is drawn when its middle lies in the ring.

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
A ring between the radii ri and ro with the frame of its outline around it,
in rows and columns of the step: the lines go to BE_XHAIR_LINES, the outline
between riOut and roOut, with its ends moved by ends into the gaps and its
inner ends cut by endsIn, to BE_XHAIR_OUTLINE. k is the tangent of half the
angle of an arc, q the cut of the ends of the lines towards the middle line
(as inner in BE_XhairRing). In every row and column the outline holds the
lines, so its frame is what it covers inside the lines and beyond them; where
the lines have no pixels in a row or a column the whole outline is drawn
there. Both lie on the same rows and columns, those of the outline.
=================
*/
static void BE_XhairRingRows(beXhairGeom_t* geom, float cx, float cy, float ri, float ro, float k, float q, float riOut, float roOut, float ends, float endsIn, float step)
{
	float px = (float)floor(cx);         /* the pixel of the center */
	float py = (float)floor(cy);
	float a, half, lo, hi;
	int throughOut, oF, oL, throughIn, iF, iL, has;
	int s;

	/* rows: the ring above and below the middle, where it is flat */
	for (a = step; a < roOut; a += step)
	{
		half = sqrt(roOut * roOut - a * a);
		lo = a < riOut ? sqrt(riOut * riOut - a * a) : 0.0f;
		if (a * q - endsIn > lo)
		{
			lo = a * q - endsIn;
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
		throughOut = (lo <= 0.0f) ? 1 : 0;         /* over the hole: the run passes over the middle */
		oF = throughOut ? 0 : (int)floor(lo) + 1;
		oL = (int)floor(hi) + 1;
		if (!throughOut && oL <= oF)
		{
			continue;
		}

		/* the lines of the ring in the same row, inside the outline */
		has = 0;
		throughIn = 0;
		iF = 0;
		iL = 0;
		if (a < ro)
		{
			half = sqrt(ro * ro - a * a);
			lo = a < ri ? sqrt(ri * ri - a * a) : 0.0f;
			if (a * q > lo)
			{
				lo = a * q;
			}
			hi = a * k;
			if (hi > half)
			{
				hi = half;
			}
			if (hi > a)
			{
				hi = a;
			}
			if (hi > lo)
			{
				throughIn = (lo <= 0.0f) ? 1 : 0;
				iF = throughIn ? 0 : (int)floor(lo) + 1;
				iL = (int)floor(hi) + 1;
				has = (throughIn || iL > iF) ? 1 : 0;
			}
		}
		for (s = 0; s < 2; s++)
		{
			float top = cy + (s ? a : -a) - step * 0.5f;

			BE_XhairSide(geom, BE_XHAIR_OUTLINE, 1, px, top, step, throughOut, oF, oL, has, iF, iL);
			if (has)
			{
				BE_XhairSide(geom, BE_XHAIR_LINES, 1, px, top, step, throughIn, iF, iL, 0, 0, 0);
			}
		}
	}

	/* columns: the ring left and right of the middle, where it is steep */
	for (a = step; a < roOut; a += step)
	{
		half = sqrt(roOut * roOut - a * a);
		lo = a < riOut ? sqrt(riOut * riOut - a * a) : 0.0f;
		if (a * q - endsIn > lo)
		{
			lo = a * q - endsIn;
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
		throughOut = (lo <= 0.0f) ? 1 : 0;
		if (throughOut)
		{
			/* over the hole: the middles from -oL to oL, oL as far as hi goes in whole pixels, one less when hi is a diagonal */
			oF = 0;
			oL = (int)floor(hi) + 1;
			if (hi >= a)
			{
				oL--;
			}
			if (oL < 1)
			{
				continue;
			}
		}
		else
		{
			/* the middles beyond lo up to hi as in a row, and the same below the middle */
			oF = (int)floor(lo) + 1;
			oL = (hi < a) ? (int)floor(hi) + 1 : (int)a;
			if (oL <= oF)
			{
				continue;
			}
		}

		/* the lines of the ring in the same column, inside the outline */
		has = 0;
		throughIn = 0;
		iF = 0;
		iL = 0;
		if (a < ro)
		{
			half = sqrt(ro * ro - a * a);
			lo = a < ri ? sqrt(ri * ri - a * a) : 0.0f;
			if (a * q > lo)
			{
				lo = a * q;
			}
			hi = a * k;
			if (hi > half)
			{
				hi = half;
			}
			if (hi > a)
			{
				hi = a;
			}
			if (hi > lo)
			{
				throughIn = (lo <= 0.0f) ? 1 : 0;
				if (throughIn)
				{
					iF = 0;
					iL = (int)floor(hi) + 1;
					if (hi >= a)
					{
						iL--;
					}
					has = iL >= 1 ? 1 : 0;
				}
				else
				{
					iF = (int)floor(lo) + 1;
					iL = (hi < a) ? (int)floor(hi) + 1 : (int)a;
					has = iL > iF ? 1 : 0;
				}
			}
		}
		for (s = 0; s < 2; s++)
		{
			float left = cx + (s ? a : -a) - step * 0.5f;

			BE_XhairSide(geom, BE_XHAIR_OUTLINE, 0, py, left, step, throughOut, oF, oL, has, iF, iL);
			if (has)
			{
				BE_XhairSide(geom, BE_XHAIR_LINES, 0, py, left, step, throughIn, iF, iL, 0, 0, 0);
			}
		}
	}
}

/*
A ring with the frame of its outline around it, as BE_XhairRingRows draws
it: rows and columns one pixel wide, or three, five ... when the list would
not hold the frame.
=================
*/
static void BE_XhairRingOut(beXhairGeom_t* geom, float cx, float cy, float ri, float ro, float k, float q, float riOut, float roOut, float ends, float endsIn)
{
	float step = 1.0f;
	int lines = geom->count[BE_XHAIR_LINES];
	int outline = geom->count[BE_XHAIR_OUTLINE];

	for (;;)
	{
		geom->count[BE_XHAIR_LINES] = lines;
		geom->count[BE_XHAIR_OUTLINE] = outline;
		geom->full = 0;
		BE_XhairRingRows(geom, cx, cy, ri, ro, k, q, riOut, roOut, ends, endsIn, step);
		if (!geom->full)
		{
			break;
		}
		step += 2.0f;
	}
}


/*
The ring of the radius (pixels) as thick as the lines, whole or with four
gaps of the width gap (pixels), and its outline of the thickness outline
(pixels): around the ring inside and out, and around the ends of the arcs,
which lie gap apart before the outline moves them. The gaps lie on the
diagonals, or on the middle lines with turn (a ring turned by 45 degrees).
With hollow the outline is a frame around the lines, drawn with them in one
go; without it lies solid under them.
=================
*/
static void BE_XhairCircle(beXhairGeom_t* geom, float cx, float cy, float radius, float thickness, float gap, float outline, int turn, int hollow)
{
	float half = gap * 0.5f;
	float inner = radius - thickness * 0.5f;
	float far = radius + thickness * 0.5f;
	float h, k, ends;
	int lines, before;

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
	lines = geom->count[BE_XHAIR_LINES];
	before = geom->count[BE_XHAIR_OUTLINE];
	if (outline > 0.0f && hollow)
	{
		if (turn)
		{
			BE_XhairRingOut(geom, cx, cy, inner, far, 1.0f, half / h, inner > outline ? inner - outline : 0.0f, far + outline, 0.0f, outline * radius / h);
		}
		else
		{
			BE_XhairRingOut(geom, cx, cy, inner, far, k, 0.0f, inner > outline ? inner - outline : 0.0f, far + outline,
			                outline * radius * 1.41421356f / (h + half), 0.0f);
		}
		if (geom->count[BE_XHAIR_LINES] == lines)
		{
			geom->count[BE_XHAIR_OUTLINE] = before;     /* arcs too short for a pixel: no outline either */
		}
		return;
	}
	if (turn)
	{
		BE_XhairRing(geom, BE_XHAIR_LINES, cx, cy, inner, far, 1.0f, 0.0f, half / h, 0.0f);
		if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > lines)
		{
			BE_XhairRing(geom, BE_XHAIR_OUTLINE, cx, cy, inner > outline ? inner - outline : 0.0f, far + outline,
			             1.0f, 0.0f, half / h, outline * radius / h);
		}
	}
	else
	{
		ends = outline * radius * 1.41421356f / (h + half);
		BE_XhairRing(geom, BE_XHAIR_LINES, cx, cy, inner, far, k, 0.0f, 0.0f, 0.0f);
		if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > lines)
		{
			BE_XhairRing(geom, BE_XHAIR_OUTLINE, cx, cy, inner > outline ? inner - outline : 0.0f, far + outline,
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

/* a piece of offsets [first, last) of the side right of the vertical middle line (sign 1) or left of it (sign -1), in the row top */
static void BE_XhairPiece(beXhairGeom_t* geom, int pass, float px, int sign, int first, int last, float top, float step)
{
	if (last <= first)
	{
		return;
	}
	if (sign > 0)
	{
		BE_XhairPush(geom, pass, px + (float)first, top, (float)(last - first), step);
	}
	else
	{
		BE_XhairPush(geom, pass, px - (float)last + 1.0f, top, (float)(last - first), step);
	}
}

/*
The frame of one piece of the outline of the diamond, the offsets from oF to
oL, around the piece of the lines in it, from lF to lL (hasL): what the
outline covers inside the lines and beyond them; the whole piece where the
lines have none.
=================
*/
static void BE_XhairBetween(beXhairGeom_t* geom, int pass, float px, int sign, int oF, int oL, int hasL, int lF, int lL, float top, float step)
{
	if (!hasL)
	{
		BE_XhairPiece(geom, pass, px, sign, oF, oL, top, step);
		return;
	}
	BE_XhairPiece(geom, pass, px, sign, oF, lF, top, step);
	BE_XhairPiece(geom, pass, px, sign, lL, oL, top, step);
}

/*
The diamond with the frame of its outline (the thickness o), in rows of the
height step. As BE_XhairDiamond cuts a side, but in every row the outline
holds the lines: its frame is what it covers inside the lines and beyond
them; where the lines have no piece in a row of the outline the whole
outline is drawn there. Both lie on the rows of the outline.
=================
*/
static void BE_XhairDiamondRows(beXhairGeom_t* geom, float cx, float cy, float length, float t, float g, float o, float step)
{
	float px = (float)floor(cx);         /* the pixel of the center */
	float py = (float)floor(cy);
	float halfO = (t + 2.0f * o) * 0.70710678f;      /* half the width of a side of the outline in a row */
	float halfL = t * 0.70710678f;                   /* of a side of the lines */
	float gapO = (g > 2.0f * o ? g - 2.0f * o : 0.0f) * 0.70710678f;   /* half the gap of the outline in a row */
	float gapL = g * 0.70710678f;                    /* of the gap of the lines */
	float u, top;
	int sx, sy, from, first, last, firstL, lastL, hasL;
	int aO, bO, aO2, bO2, aL, bL, aL2, bL2, hasA, hasB, hasAL, hasBL, cut;

	for (sx = -1; sx <= 1; sx += 2)
	{
		for (sy = -1; sy <= 1; sy += 2)
		{
			/* the rows of the side from the horizontal middle line up to its corner, bands of the height
			   step around their middles u, the first band around the center: the side on the right of the
			   vertical middle line takes the pixels on that line. In the band of the center the side above
			   and the side below are one row: the one below draws it */
			for (u = sy > 0 ? 0.0f : step; u <= length + halfO; u += step)
			{
				top = py + sy * u - (step - 1.0f) * 0.5f;
				from = sx > 0 ? 0 : 1;

				/* the side of the outline runs from length - u - halfO to length + halfO - u across the row */
				first = (int)floor(length - u - halfO) + 1;
				if (first < from)
				{
					first = from;
				}
				last = (int)floor(length - u + halfO) + 1;
				if (last <= first)
				{
					continue;
				}
				/* the gap runs from u - gapO to u + gapO across the row: one piece up to it, towards the
				   corner above or below, one past it, towards the corner left or right */
				aO = first;
				bO = last;
				cut = (int)floor(u - gapO);
				hasA = cut >= first ? 1 : 0;
				if (hasA && cut + 1 < bO)
				{
					bO = cut + 1;
				}
				aO2 = first;
				bO2 = last;
				cut = (int)floor(u + gapO) + 1;
				hasB = cut < last ? 1 : 0;
				if (hasB && cut > aO2)
				{
					aO2 = cut;
				}

				/* the pieces of the lines, the same way; the side of the lines lies in the rows up to length + halfL,
				   inside those of the outline */
				aL = bL = aL2 = bL2 = 0;
				hasAL = hasBL = 0;
				hasL = 0;
				if (u <= length + halfL)
				{
					firstL = (int)floor(length - u - halfL) + 1;
					if (firstL < from)
					{
						firstL = from;
					}
					lastL = (int)floor(length - u + halfL) + 1;
					hasL = lastL > firstL ? 1 : 0;
					if (hasL)
					{
						aL = firstL;
						bL = lastL;
						cut = (int)floor(u - gapL);
						hasAL = cut >= firstL ? 1 : 0;
						if (hasAL && cut + 1 < bL)
						{
							bL = cut + 1;
						}
						aL2 = firstL;
						bL2 = lastL;
						cut = (int)floor(u + gapL) + 1;
						hasBL = cut < lastL ? 1 : 0;
						if (hasBL && cut > aL2)
						{
							aL2 = cut;
						}
					}
				}
				if (hasAL)
				{
					BE_XhairPiece(geom, BE_XHAIR_LINES, px, sx, aL, bL, top, step);
				}
				if (hasBL)
				{
					BE_XhairPiece(geom, BE_XHAIR_LINES, px, sx, aL2, bL2, top, step);
				}
				/* the frame of the outline around each piece of the lines; where the outline has a
				   piece and the lines none, beyond their corner, it is drawn whole */
				if (hasA)
				{
					BE_XhairBetween(geom, BE_XHAIR_OUTLINE, px, sx, aO, bO, hasAL, aL, bL, top, step);
				}
				if (hasB)
				{
					BE_XhairBetween(geom, BE_XHAIR_OUTLINE, px, sx, aO2, bO2, hasBL, aL2, bL2, top, step);
				}
			}
		}
	}
}

/*
The diamond with its lines and the frame of its outline (the thickness o):
rows one pixel high, or three, five ... when the list would not hold the
frame.
=================
*/
static void BE_XhairDiamondOut(beXhairGeom_t* geom, float cx, float cy, float length, float t, float g, float o)
{
	float step = 1.0f;
	int lines = geom->count[BE_XHAIR_LINES];
	int outline = geom->count[BE_XHAIR_OUTLINE];

	for (;;)
	{
		geom->count[BE_XHAIR_LINES] = lines;
		geom->count[BE_XHAIR_OUTLINE] = outline;
		geom->full = 0;
		BE_XhairDiamondRows(geom, cx, cy, length, t, g, o, step);
		if (!geom->full)
		{
			break;
		}
		step += 2.0f;
	}
}

/*
Four corners of a square around cx, cy: the sides lie h (pixels) from the
center and are t thick, and each has a gap g (pixels) wide in its middle. o
grows the corners on all four sides, beyond the ends of the sides too (the
outline). No pixel is drawn twice: a vertical side stops at the horizontal
one, and the ends of the sides stay on their side of the middle, where with
lines of odd thickness the side on the right and below takes the pixel of
the middle. The rectangles go to rect: up to two for a corner, its
horizontal side and its vertical one.
=================
*/
static int BE_XhairSquareRects(float rect[8][4], float cx, float cy, float h, float t, float g, float o)
{
	float out = h + t * 0.5f + o;    /* the outer edge of the sides */
	float in = h - t * 0.5f - o;     /* the inner edge */
	float end = g * 0.5f - o;        /* the end of a side, at the gap */
	float len = out - end;           /* of a horizontal side: from the gap past the corner */
	float leg;                       /* of a vertical side: from the gap to the horizontal side */
	float across;                    /* where a horizontal side starts across: at its inner edge, or at the gap when the gap reaches the corner */
	int middle = ((int)t & 1) != 0;  /* the center is the middle of a pixel: an end at the center is half a pixel off */
	int sx, sy, n = 0;

	if (end < 0.0f)
	{
		end = 0.0f;
	}
	if (len <= 0.0f)
	{
		return 0;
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

			BE_XhairRect(rect[n], cx, cy, sx * ex, sx * out, sy * ay, sy * out);
			n++;
			if (leg > 0.0f)
			{
				BE_XhairRect(rect[n], cx, cy, sx * in, sx * out, sy * ey, sy * in);
				n++;
			}
		}
	}
	return n;
}

static void BE_XhairSquare(beXhairGeom_t* geom, int pass, float cx, float cy, float h, float t, float g, float o)
{
	float rect[8][4];
	int n, i;

	n = BE_XhairSquareRects(rect, cx, cy, h, t, g, o);
	for (i = 0; i < n; i++)
	{
		BE_XhairPushRect(geom, pass, rect[i]);
	}
}

/*
The rectangle r without the rectangles cut[0 .. n): what is left of it, as
rectangles. Swept along x, from one side of r or of a cut to the next: the
free parts of the strip between the cuts over it, by their lower edges
sorted. The parts that are the same as in the strip before go on, so a
strip of the rectangle is one rectangle as long as its parts last.
=================
*/
/* (the arrays are not const: the QVM compiler takes no pointer to a const array) */
static void BE_XhairCut(beXhairGeom_t* geom, int pass, const float* r, float cut[][4], int n)
{
	float edge[2 * BE_XHAIR_MAX_CUTS + 2];        /* where the cover changes along x: the sides of r and of the cuts in it, sorted */
	float over[BE_XHAIR_MAX_CUTS][2];            /* the cuts over one strip of r, by their lower edge */
	float cur[BE_XHAIR_MAX_CUTS + 1][2];         /* the free parts of a strip: from, to */
	float held[BE_XHAIR_MAX_CUTS + 1][2];        /* the free parts of the strip before, held back to be made longer */
	float x0 = r[0], x1 = r[0] + r[2], y0 = r[1], y1 = r[1] + r[3];
	float left = 0.0f, width = 0.0f;            /* of the parts held back */
	float x, a, b, to;
	int heldCount = 0;
	int edges = 1, cuts, parts, same;
	int i, j, k, m;

	edge[0] = x0;
	for (i = 0; i < n; i++)
	{
		for (j = 0; j < 2; j++)
		{
			x = cut[i][0] + j * cut[i][2];
			if (x <= x0 || x >= x1)
			{
				continue;
			}
			for (k = 0; k < edges && edge[k] < x; k++)
			{
			}
			if (k < edges && edge[k] == x)
			{
				continue;
			}
			for (m = edges; m > k; m--)
			{
				edge[m] = edge[m - 1];
			}
			edge[k] = x;
			edges++;
		}
	}
	edge[edges] = x1;

	for (k = 0; k < edges; k++)
	{
		/* the cuts over this strip of r */
		cuts = 0;
		for (i = 0; i < n; i++)
		{
			a = cut[i][1];
			b = a + cut[i][3];
			if (cut[i][0] > edge[k] || cut[i][0] + cut[i][2] < edge[k + 1] || a >= y1 || b <= y0)
			{
				continue;
			}
			if (a < y0)
			{
				a = y0;
			}
			if (b > y1)
			{
				b = y1;
			}
			for (j = cuts; j > 0 && over[j - 1][0] > a; j--)
			{
				over[j][0] = over[j - 1][0];
				over[j][1] = over[j - 1][1];
			}
			over[j][0] = a;
			over[j][1] = b;
			cuts++;
		}
		/* what the strip keeps between them */
		parts = 0;
		a = y0;
		for (i = 0; i <= cuts; i++)
		{
			to = (i < cuts) ? over[i][0] : y1;
			if (to > a)
			{
				cur[parts][0] = a;
				cur[parts][1] = to;
				parts++;
			}
			if (i < cuts && over[i][1] > a)
			{
				a = over[i][1];
			}
		}
		/* the same parts as in the strip before go on */
		same = heldCount == parts ? 1 : 0;
		for (i = 0; same && i < parts; i++)
		{
			same = cur[i][0] == held[i][0] && cur[i][1] == held[i][1] ? 1 : 0;
		}
		if (same)
		{
			width += edge[k + 1] - edge[k];
			continue;
		}
		for (i = 0; i < heldCount; i++)
		{
			BE_XhairPush(geom, pass, left, held[i][0], width, held[i][1] - held[i][0]);
		}
		for (i = 0; i < parts; i++)
		{
			held[i][0] = cur[i][0];
			held[i][1] = cur[i][1];
		}
		heldCount = parts;
		left = edge[k];
		width = edge[k + 1] - edge[k];
	}
	for (i = 0; i < heldCount; i++)
	{
		BE_XhairPush(geom, pass, left, held[i][0], width, held[i][1] - held[i][0]);
	}
}

/*
The outline of the cross or of the square as a frame: each of its nsolid
rectangles, the lines grown by the thickness of the outline, without the
nlines rectangles of the lines, and without the rectangles of the outline
before it, which overlap it at the corners.
=================
*/
static void BE_XhairFrame(beXhairGeom_t* geom, int pass, float (*solid)[4], int nsolid, float (*lines)[4], int nlines)
{
	float cut[BE_XHAIR_MAX_CUTS][4];
	int i, j, k, n;

	for (i = 0; i < nsolid; i++)
	{
		n = 0;
		for (j = 0; j < nlines; j++)
		{
			for (k = 0; k < 4; k++)
			{
				cut[n][k] = lines[j][k];
			}
			n++;
		}
		for (j = 0; j < i; j++)
		{
			for (k = 0; k < 4; k++)
			{
				cut[n][k] = solid[j][k];
			}
			n++;
		}
		BE_XhairCut(geom, pass, solid[i], cut, n);
	}
}

/* the largest square around the dot, pixels of a side, whose frame is cut by the lines and by their frame; a larger one is four whole bars */
#define BE_XHAIR_DOT_FRAME_MAX    256
#define BE_XHAIR_DOT_FRAME_WORDS  (BE_XHAIR_DOT_FRAME_MAX / 32)
/* free runs of pixels a row of that square holds at most: every second pixel */
#define BE_XHAIR_DOT_FRAME_RUNS   (BE_XHAIR_DOT_FRAME_MAX / 2 + 2)

/* the pixels of the square of the dot frame from the column xa to xb and the row ya to yb, in the words of their rows */
static void BE_XhairDotTake(unsigned int taken[BE_XHAIR_DOT_FRAME_MAX][BE_XHAIR_DOT_FRAME_WORDS], int xa, int xb, int ya, int yb)
{
	int x, y;

	for (y = ya; y < yb; y++)
	{
		for (x = xa; x < xb; x++)
		{
			taken[y][x >> 5] |= 1u << (x & 31);
		}
	}
}

/*
The outline of the dot as a frame: what the square the dot grown by o
(pixels) covers besides the dot itself, besides the lines and besides the
frame of the lines, which are drawn before it. The square is taken as a
grid of pixels, the pixels the others cover marked; the free ones are drawn
as rectangles: the rows that are alike follow each other in bands, and a
run of free pixels that lies the same in band after band is one rectangle.
=================
*/
static void BE_XhairDotFrame(beXhairGeom_t* geom, int pass, float cx, float cy, float size, float o)
{
	static unsigned int taken[BE_XHAIR_DOT_FRAME_MAX][BE_XHAIR_DOT_FRAME_WORDS];
	int start[2][BE_XHAIR_DOT_FRAME_RUNS];     /* the runs of free pixels in a band: where each starts, in pixels from the left side of the square */
	int width[2][BE_XHAIR_DOT_FRAME_RUNS];
	int from[2][BE_XHAIR_DOT_FRAME_RUNS];      /* the row a run starts in: one rectangle as long as it goes on */
	int runs[2];
	int cur = 0, old = 1;                      /* the band that starts now and the band before it */
	float x0 = cx - size * 0.5f - o;           /* the sides of the square */
	float y0 = cy - size * 0.5f - o;
	int side = BE_XhairRound(size + 2.0f * o);
	int inside = BE_XhairRound(o);             /* the dot lies this far from the sides of the square */
	int words = (side + 31) >> 5;
	int x, y, w, p, i, j, n, a;

	runs[0] = 0;
	runs[1] = 0;
	if (side <= 0)
	{
		return;
	}
	if (words > BE_XHAIR_DOT_FRAME_WORDS)
	{
		/* too large for the grid: four bars, and the lines lie over them */
		BE_XhairPush(geom, pass, x0, y0, (float)side, o);
		BE_XhairPush(geom, pass, x0, y0 + (float)side - o, (float)side, o);
		BE_XhairPush(geom, pass, x0, y0 + o, o, (float)side - 2.0f * o);
		BE_XhairPush(geom, pass, x0 + (float)side - o, y0 + o, o, (float)side - 2.0f * o);
		return;
	}
	for (y = 0; y < side; y++)
	{
		for (w = 0; w < words; w++)
		{
			taken[y][w] = 0u;
		}
	}
	/* the dot, then the lines and their frame where they reach into the square */
	BE_XhairDotTake(taken, inside, side - inside, inside, side - inside);
	for (p = 0; p < BE_XHAIR_PASSES; p++)
	{
		if (p == BE_XHAIR_LINES || p == BE_XHAIR_OUTLINE)
		{
			for (i = 0; i < geom->count[p]; i++)
			{
				const float* r = geom->rect[p][i];
				int xa = BE_XhairRound(r[0]) - BE_XhairRound(x0);
				int xb = xa + BE_XhairRound(r[2]);
				int ya = BE_XhairRound(r[1]) - BE_XhairRound(y0);
				int yb = ya + BE_XhairRound(r[3]);

				if (xa < side && xb > 0 && ya < side && yb > 0)
				{
					BE_XhairDotTake(taken, xa > 0 ? xa : 0, xb < side ? xb : side, ya > 0 ? ya : 0, yb < side ? yb : side);
				}
			}
		}
	}

	/* the rows, one band after another; the row side ends the last band */
	for (y = 0; ; y++)
	{
		int same = 0;         /* the row is like the one before and goes on in its band */

		if (y > 0 && y < side)
		{
			same = 1;
			for (w = 0; w < words; w++)
			{
				if (taken[y][w] != taken[y - 1][w])
				{
					same = 0;
					break;
				}
			}
		}
		if (same)
		{
			continue;
		}
		/* the free runs of the row that starts the new band */
		n = 0;
		if (y < side)
		{
			a = -1;
			for (x = 0; x < side; x++)
			{
				if (!(taken[y][x >> 5] & (1u << (x & 31))))
				{
					if (a < 0)
					{
						a = x;
					}
				}
				else if (a >= 0)
				{
					start[cur][n] = a;
					width[cur][n] = x - a;
					from[cur][n] = y;
					n++;
					a = -1;
				}
			}
			if (a >= 0)
			{
				start[cur][n] = a;
				width[cur][n] = side - a;
				from[cur][n] = y;
				n++;
			}
		}
		/* the runs of the band before: one that lies the same in the new band goes on, the others end here */
		j = 0;
		for (i = 0; i < runs[old]; i++)
		{
			int going = 0;

			while (j < n)
			{
				if (start[cur][j] < start[old][i])
				{
					j++;
				}
				else if (start[cur][j] == start[old][i] && width[cur][j] == width[old][i])
				{
					from[cur][j] = from[old][i];
					j++;
					going = 1;
					break;
				}
				else
				{
					break;
				}
			}
			if (!going)
			{
				BE_XhairPush(geom, pass, x0 + (float)start[old][i], y0 + (float)from[old][i], (float)width[old][i], (float)(y - from[old][i]));
			}
		}
		if (y >= side)
		{
			break;
		}
		runs[cur] = n;
		old = cur;
		cur = 1 - cur;
	}
}

/*
The dot out of the frame of the lines: a rectangle of the frame that lies
over the dot is replaced by what lies around the dot, so nothing of the
frame shows under a dot made transparent.
=================
*/
static void BE_XhairDotCut(beXhairGeom_t* geom, const float* dot)
{
	int i = geom->count[BE_XHAIR_OUTLINE];

	while (i > 0)
	{
		float* r = geom->rect[BE_XHAIR_OUTLINE][--i];
		float part[4][4];
		float xa, xb, ya, yb, mx, mxb;
		int n, m = 0, j, k, shift;

		if (!(r[0] < dot[0] + dot[2] && r[0] + r[2] > dot[0] && r[1] < dot[1] + dot[3] && r[1] + r[3] > dot[1]))
		{
			continue;
		}
		xa = r[0];
		xb = r[0] + r[2];
		ya = r[1];
		yb = r[1] + r[3];
		mx = xa > dot[0] ? xa : dot[0];
		mxb = xb < dot[0] + dot[2] ? xb : dot[0] + dot[2];
		/* left of the dot, right of it, above it, below it */
		if (dot[0] > xa)
		{
			part[m][0] = xa;
			part[m][1] = ya;
			part[m][2] = dot[0] - xa;
			part[m][3] = yb - ya;
			m++;
		}
		if (dot[0] + dot[2] < xb)
		{
			part[m][0] = dot[0] + dot[2];
			part[m][1] = ya;
			part[m][2] = xb - dot[0] - dot[2];
			part[m][3] = yb - ya;
			m++;
		}
		if (dot[1] > ya)
		{
			part[m][0] = mx;
			part[m][1] = ya;
			part[m][2] = mxb - mx;
			part[m][3] = dot[1] - ya;
			m++;
		}
		if (dot[1] + dot[3] < yb)
		{
			part[m][0] = mx;
			part[m][1] = dot[1] + dot[3];
			part[m][2] = mxb - mx;
			part[m][3] = yb - dot[1] - dot[3];
			m++;
		}
		/* the rectangles after this one are final: they make room for the parts, or close up
		   behind fewer of them */
		n = geom->count[BE_XHAIR_OUTLINE];
		shift = m - 1;
		if (n + shift > BE_XHAIR_MAX_RECTS)
		{
			continue;     /* no room: the rectangle stays, under the dot */
		}
		if (shift < 0)
		{
			for (j = i + 1; j < n; j++)
			{
				for (k = 0; k < 4; k++)
				{
					geom->rect[BE_XHAIR_OUTLINE][j + shift][k] = geom->rect[BE_XHAIR_OUTLINE][j][k];
				}
			}
		}
		else
		{
			for (j = n - 1; j > i; j--)
			{
				for (k = 0; k < 4; k++)
				{
					geom->rect[BE_XHAIR_OUTLINE][j + shift][k] = geom->rect[BE_XHAIR_OUTLINE][j][k];
				}
			}
		}
		for (j = 0; j < m; j++)
		{
			for (k = 0; k < 4; k++)
			{
				geom->rect[BE_XHAIR_OUTLINE][i + j][k] = part[j][k];
			}
		}
		geom->count[BE_XHAIR_OUTLINE] = n + shift;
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
lists, one per pass. unit is the size of one unit in pixels. With hollow
the outlines are frames around the lines and around the dot; without it
they lie solid under them.
=================
*/
static void BE_XhairBuildMode(const beXhairStyle_t* style, float unit, float cx, float cy, beXhairGeom_t* geom, int hollow)
{
	float thickness, dot, gap, length, outline, dotOutline;
	float lines[8][4], solid[8][4], box[4];
	int nlines, nsolid;
	int before;      /* rectangles of the lines before a shape was added */
	int onPixel;     /* the center lies in the middle of a pixel, not on a boundary */
	int i;

	for (i = 0; i < BE_XHAIR_PASSES; i++)
	{
		geom->count[i] = 0;
	}
	geom->full = 0;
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
			BE_XhairCircle(geom, cx, cy, length, thickness, gap, outline, style->turn, hollow);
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
				before = geom->count[BE_XHAIR_LINES];
				if (hollow && outline > 0.0f)
				{
					nlines = geom->count[BE_XHAIR_OUTLINE];
					BE_XhairDiamondOut(geom, cx, cy, length, thickness, gap, outline);
					/* no lines (the gap took the sides): no outline either */
					if (geom->count[BE_XHAIR_LINES] == before)
					{
						geom->count[BE_XHAIR_OUTLINE] = nlines;
					}
				}
				else
				{
					/* no lines (the gap took the sides): no outline either */
					BE_XhairDiamond(geom, BE_XHAIR_LINES, cx, cy, length, thickness, gap, 0.0f);
					if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > before)
					{
						BE_XhairDiamond(geom, BE_XHAIR_OUTLINE, cx, cy, length, thickness, gap, outline);
					}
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
				if (hollow)
				{
					/* no lines (the gap took the sides): no outline either */
					nlines = BE_XhairSquareRects(lines, cx, cy, length, thickness, gap, 0.0f);
					for (i = 0; i < nlines; i++)
					{
						BE_XhairPushRect(geom, BE_XHAIR_LINES, lines[i]);
					}
					if (outline > 0.0f && nlines > 0)
					{
						nsolid = BE_XhairSquareRects(solid, cx, cy, length, thickness, gap, outline);
						BE_XhairFrame(geom, BE_XHAIR_OUTLINE, solid, nsolid, lines, nlines);
					}
				}
				else
				{
					/* no lines (the gap took the sides): no outline either */
					before = geom->count[BE_XHAIR_LINES];
					BE_XhairSquare(geom, BE_XHAIR_LINES, cx, cy, length, thickness, gap, 0.0f);
					if (outline > 0.0f && geom->count[BE_XHAIR_LINES] > before)
					{
						BE_XhairSquare(geom, BE_XHAIR_OUTLINE, cx, cy, length, thickness, gap, outline);
					}
				}
			}
		}
	}
	else if (style->shape == BE_XHAIR_X)
	{
		if (style->length > 0.0f)
		{
			if (hollow)
			{
				/* without an outline the frame is empty and the lines are left, in whole rows when they are long too */
				BE_XhairXFrame(geom, cx, cy, thickness, gap, length, outline);
			}
			else
			{
				if (outline > 0.0f)
				{
					BE_XhairX(geom, BE_XHAIR_OUTLINE, cx, cy, thickness + 2.0f * outline, gap - outline, length + 2.0f * outline);
				}
				BE_XhairX(geom, BE_XHAIR_LINES, cx, cy, thickness, gap, length);
			}
		}
	}
	else
	{
		if (((int)thickness & 1) != 0)
		{
			/* the lines cover the pixel of the center: whole pixels stay free between them and it */
			gap = gap > 0.0f ? gap + 0.5f : -0.5f;
		}
		if (style->length > 0.0f)
		{
			/* no lines: their outline has nothing to grow */
			if (hollow)
			{
				BE_XhairCrossRects(lines, cx, cy, thickness, gap, length);
				for (i = 0; i < 4; i++)
				{
					BE_XhairPushRect(geom, BE_XHAIR_LINES, lines[i]);
				}
				if (outline > 0.0f)
				{
					BE_XhairCrossRects(solid, cx, cy, thickness + 2.0f * outline, gap - outline, length + 2.0f * outline);
					BE_XhairFrame(geom, BE_XHAIR_OUTLINE, solid, 4, lines, 4);
				}
			}
			else
			{
				if (outline > 0.0f)
				{
					BE_XhairCross(geom, BE_XHAIR_OUTLINE, cx, cy, thickness + 2.0f * outline, gap - outline, length + 2.0f * outline);
				}
				BE_XhairCross(geom, BE_XHAIR_LINES, cx, cy, thickness, gap, length);
			}
		}
	}

	if (style->dot && dot > 0.0f)
	{
		box[0] = cx - dot * 0.5f;
		box[1] = cy - dot * 0.5f;
		box[2] = dot;
		box[3] = dot;
		BE_XhairPushRect(geom, BE_XHAIR_DOT, box);
		if (hollow)
		{
			BE_XhairDotCut(geom, box);
			if (dotOutline > 0.0f)
			{
				BE_XhairDotFrame(geom, BE_XHAIR_DOT_OUTLINE, cx, cy, dot, dotOutline);
			}
		}
		else if (dotOutline > 0.0f)
		{
			BE_XhairDot(geom, BE_XHAIR_DOT_OUTLINE, cx, cy, dot + 2.0f * dotOutline);
		}
	}
}

/*
The crosshair of the style around the screen point cx, cy (pixels) in rect
lists, one per pass. unit is the size of one unit in pixels. The outline is
a frame: with the lines or the dot made transparent, only the frame is left.
=================
*/
static void BE_XhairBuild(const beXhairStyle_t* style, float unit, float cx, float cy, beXhairGeom_t* geom)
{
	BE_XhairBuildMode(style, unit, cx, cy, geom, 1);
}

/*
The same crosshair with its outlines solid under the lines and under the
dot, as they were before the frame. The tests take it as what the frame
with the lines has to cover.
=================
*/
static void BE_XhairBuildSolid(const beXhairStyle_t* style, float unit, float cx, float cy, beXhairGeom_t* geom)
{
	BE_XhairBuildMode(style, unit, cx, cy, geom, 0);
}

/*
The gap of the style as a share of its size: the part of the crosshair
from 0 to 1 that stays empty in its middle, whatever its size (the menu
shows it in percent, as it shows the opacities). The shape and the turn
of the style must be set, the size is in units; the gap and the length of
the style are set here, in units too, as the builder takes them. The size
is the whole reach of the crosshair, the same for every shape:
  lines     from the gap out to the size: the length becomes what is
            left of the size
  square    the empty middle of each side, this share of the side
  diamond   the same on each of its sides, this share of the side
  circle    the chord between the ends of the arcs, as wide as this share
            of a quarter of the ring: at 1 no arc is left
=================
*/
static void BE_XhairGapShare(beXhairStyle_t* style, float size, float share)
{
	float part;

	if (share < 0.0f)
	{
		share = 0.0f;
	}
	if (share > 1.0f)
	{
		share = 1.0f;
	}
	if (size < 0.0f)
	{
		size = 0.0f;
	}
	style->length = size;
	if (share >= 1.0f)
	{
		/* nothing is left of the lines, of the ring or of the square: the dot alone, if there is one */
		style->gap = size;
		style->length = 0.0f;
		return;
	}
	part = size * share;
	if (style->shape == BE_XHAIR_CIRCLE)
	{
		/* the half chord of a gap is the sine of its half angle, this share of 45 degrees */
		style->gap = 2.0f * size * (float)sin(share * 0.78539816f);
	}
	else if (style->shape == BE_XHAIR_SQUARE)
	{
		style->gap = style->turn ? part * 1.41421356f : part * 2.0f;
	}
	else
	{
		style->gap = part;
		style->length = size - part;
	}
}

#endif
