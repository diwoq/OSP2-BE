#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdlib>
#include <cstring>

/* the builder takes sin, sqrt and floor from q_shared.h, which this test does not include */
using std::floor;
using std::sin;
using std::sqrt;

#include <be_ui/shared/be_crosshair_px.h>

namespace
{
  /* a cross of the given thickness, gap and length (units), no dot, no outline */
  beXhairStyle_t cross(float thickness, float gap, float length)
  {
    beXhairStyle_t s;
    s.shape = BE_XHAIR_CROSS;
    s.thickness = thickness;
    s.gap = gap;
    s.length = length;
    s.dot = 0;
    s.dotSize = 0.0f;
    s.outline = 0.0f;
    s.dotOutline = 0.0f;
    s.turn = 0;
    return s;
  }

  /* built lists that stay inside the table and hold only visible rectangles. The outline lies
     solid under the lines here, as it was before it became a frame: the reference the frame is
     compared with in test_be_crosshair_frame.cxx, which tests what the game draws */
  beXhairGeom_t build(const beXhairStyle_t& s, float unit, float cx, float cy)
  {
    beXhairGeom_t g;
    BE_XhairBuildSolid(&s, unit, cx, cy, &g);
    for (int pass = 0; pass < BE_XHAIR_PASSES; pass++)
    {
      REQUIRE(g.count[pass] >= 0);
      REQUIRE(g.count[pass] <= BE_XHAIR_MAX_RECTS);
      for (int i = 0; i < g.count[pass]; i++)
      {
        const float* r = g.rect[pass][i];
        REQUIRE(r[2] > 0.0f);
        REQUIRE(r[3] > 0.0f);
      }
    }
    return g;
  }

  bool hasRect(const beXhairGeom_t& g, int pass, float x, float y, float w, float h)
  {
    for (int i = 0; i < g.count[pass]; i++)
    {
      const float* r = g.rect[pass][i];
      if (r[0] == x && r[1] == y && r[2] == w && r[3] == h)
      {
        return true;
      }
    }
    return false;
  }

/* the rectangles of a pass are whole pixels */
static void wholePixels(const beXhairGeom_t& g, int pass)
{
  for (int i = 0; i < g.count[pass]; i++)
  {
    const float* r = g.rect[pass][i];
    REQUIRE(r[0] == floor(r[0]));
    REQUIRE(r[1] == floor(r[1]));
    REQUIRE(r[2] == floor(r[2]));
    REQUIRE(r[3] == floor(r[3]));
    REQUIRE(r[2] >= 1.0f);
  }
}

  const int OUTLINE = BE_XHAIR_OUTLINE;
  const int LINES = BE_XHAIR_LINES;
  const int DOT = BE_XHAIR_DOT;
  const int DOT_OUTLINE = BE_XHAIR_DOT_OUTLINE;

  /* the circle and the square around 100.25, 100.75: the circle in the middle of the pixel 100, the square
     on its boundary or around its middle by the thickness */
  const float CX = 100.25f;
  const float CY = 100.75f;

  /* what the rectangles of a pass cover, pixel by pixel, in a window of 256 pixels around the crosshair */
  class Cover
  {
  public:
    Cover()
    {
      memset(hit, 0, sizeof(hit));
      outside = 0;
    }

    /* the rectangles lie on the pixel grid; count the ones covering each pixel */
    void add(const beXhairGeom_t& g, int pass)
    {
      for (int i = 0; i < g.count[pass]; i++)
      {
        const float* r = g.rect[pass][i];
        int x0 = (int)r[0];
        int y0 = (int)r[1];
        int x1 = x0 + (int)r[2];
        int y1 = y0 + (int)r[3];

        REQUIRE((float)x0 == r[0]);
        REQUIRE((float)y0 == r[1]);
        REQUIRE((float)(x1 - x0) == r[2]);
        REQUIRE((float)(y1 - y0) == r[3]);
        for (int y = y0; y < y1; y++)
        {
          for (int x = x0; x < x1; x++)
          {
            if (x >= 0 && y >= 0 && x < N && y < N)
            {
              hit[y][x]++;
            }
            else
            {
              outside++;
            }
          }
        }
      }
    }

    /* how many rectangles cover the pixel holding the point */
    int at(float x, float y) const
    {
      int px = (int)floor(x);
      int py = (int)floor(y);

      if (px < 0 || py < 0 || px >= N || py >= N)
      {
        return -1;
      }
      return hit[py][px];
    }

    static const int N = 256;
    unsigned char hit[N][N];
    int outside;   /* pixels outside the window */
  };

  /* no pixel drawn twice, and every pixel of the lines under the outline */
  static void checkCover(const Cover& lines, const Cover& out)
  {
    int twice = 0;
    int free = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        if (lines.hit[y][x] > 1 || out.hit[y][x] > 1)
        {
          twice++;
        }
        if (lines.hit[y][x] && !out.hit[y][x])
        {
          free++;
        }
      }
    }
    REQUIRE(twice == 0);
    REQUIRE(free == 0);
  }

  /* a circle around 100.5, 100.5: every pixel between the radii, and their number from least to most */
  static void checkRing(const Cover& c, float inner, float outer, float least, float most)
  {
    int n = 0;
    int out = 0;
    int twice = 0;

    REQUIRE(c.outside == 0);
    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        if (!c.hit[y][x])
        {
          continue;
        }
        float dx = x + 0.5f - 100.5f;
        float dy = y + 0.5f - 100.5f;
        float rho = sqrt(dx * dx + dy * dy);

        if (rho < inner - 0.01f || rho > outer + 0.01f)
        {
          out++;
        }
        if (c.hit[y][x] > 1)
        {
          twice++;
        }
        n++;
      }
    }
    REQUIRE(out == 0);
    REQUIRE(twice == 0);
    REQUIRE((float)n >= least);
    REQUIRE((float)n <= most);
  }

  /* the same after a quarter turn around the pixel of the center (the center lies in its middle) */
  static void checkTurn(const Cover& c, int center)
  {
    int wrong = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        int tx = 2 * center - y;
        int ty = x;
        int image = (tx >= 0 && ty >= 0 && tx < Cover::N && ty < Cover::N) ? c.hit[ty][tx] : 0;

        if (c.hit[y][x] ? image != 1 : image > 0)
        {
          wrong++;
        }
      }
    }
    REQUIRE(wrong == 0);
  }

  /* the same after a mirror in the vertical middle line of the pixel of the center */
  static void checkMirror(const Cover& c, int center)
  {
    int wrong = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        int mx = 2 * center - x;
        int image = (mx >= 0 && mx < Cover::N) ? c.hit[y][mx] : 0;

        if (c.hit[y][x] ? image != 1 : image > 0)
        {
          wrong++;
        }
      }
    }
    REQUIRE(wrong == 0);
  }

  /* how many pixels a pass covers */
  static int pixels(const Cover& c)
  {
    int n = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        n += c.hit[y][x] ? 1 : 0;
      }
    }
    return n;
  }

  /* the circle of the style: the radius radius, the lines thick, gap between the ends of the arcs */
  static beXhairStyle_t circle(float radius, float thick, float gap, float outline)
  {
    beXhairStyle_t s = cross(thick, gap, radius);

    s.shape = BE_XHAIR_CIRCLE;
    s.outline = outline;
    return s;
  }

  /* the square of the style: the sides length from the center, the lines thick, the gap in the middle of the sides */
  static beXhairStyle_t square(float length, float thick, float gap, float outline)
  {
    beXhairStyle_t s = cross(thick, gap, length);

    s.shape = BE_XHAIR_SQUARE;
    s.outline = outline;
    return s;
  }

  /* the part of a ring left by four gaps as wide (a chord) as gap on a circle of the radius radius */
  static float ringPart(float radius, float gap)
  {
    float half = gap * 0.5f / radius;

    if (half >= 1.0f)
    {
      return 0.0f;
    }
    return 1.0f - 4.0f * (2.0f * std::asin(half)) / (2.0f * 3.14159265f);
  }

  static float ringArea(float inner, float outer)
  {
    return 3.14159265f * (outer * outer - inner * inner);
  }

  /* the gap of a square in whole pixels, as the builder makes it: at least one, and odd with lines of odd thickness */
  static float squareGap(float gap, float thick)
  {
    int g = (int)floor(gap + 0.5f);

    if (g < 1)
    {
      g = 1;
    }
    if ((g & 1) != ((int)thick & 1))
    {
      g++;
    }
    return (float)g;
  }

  /* the outline is the lines grown by o pixels on every side: every pixel of the outline has a
     pixel of the lines within o of it on both axes, and every such pixel is in the outline */
  static void checkGrown(const Cover& lines, const Cover& out, int o, int from, int to)
  {
    int wrong = 0;

    for (int y = from; y < to; y++)
    {
      for (int x = from; x < to; x++)
      {
        int grown = 0;

        for (int dy = -o; dy <= o && !grown; dy++)
        {
          for (int dx = -o; dx <= o; dx++)
          {
            if (lines.hit[y + dy][x + dx])
            {
              grown = 1;
              break;
            }
          }
        }
        if (grown != (out.hit[y][x] != 0))
        {
          wrong++;
        }
      }
    }
    REQUIRE(wrong == 0);
  }

  /* the outline of a diamond lies as far inside its lines as outside them: from every pixel of
     the lines, the layers of the side's band (pixels with the same distance along the side) up
     to the outline's reach are outline too, on both sides, where the gap does not cut them */
  static void checkDiamondOutline(const Cover& lines, const Cover& out, float length, float thick, float o, float gap)
  {
    const float k = 0.70710678f;
    int edge = (int)floor(thick * k);                        /* the last layer of the lines */
    int reach = (int)floor((thick + 2.0f * o) * k);          /* the last layer of the outline */
    float cut = (gap > 2.0f * o ? gap - 2.0f * o : 0.0f) * k;   /* half the gap of the outline, across a row */
    int wrong = 0;
    int checked = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        int w = x - 100;      /* from the pixel of the center */
        int u = y - 100;
        int layer;

        if (!lines.hit[y][x])
        {
          continue;
        }
        if (w < 0)
        {
          w = -w;
        }
        if (u < 0)
        {
          u = -u;
        }
        layer = w + u - (int)length;
        if (layer > edge || -layer > edge)
        {
          continue;
        }
        for (int side = -1; side <= 1; side += 2)
        {
          /* across the row, step by step, as long as the layers stay within the outline's reach */
          for (int n = 1; ; n++)
          {
            int wn = w + side * n;     /* across the row: the next pixel of the side */
            int layer2;
            int xn;

            if (wn < 0)
            {
              wn = -wn;       /* past the vertical middle line: the other side of the diamond, its layers counted from there */
            }
            layer2 = wn + u - (int)length;
            if (layer2 > reach || -layer2 > reach)
            {
              break;
            }
            if ((float)wn - (float)u < cut && (float)u - (float)wn < cut)
            {
              continue;       /* the gap of the outline */
            }
            xn = x >= 100 ? 100 + wn : 100 - wn;
            checked++;
            if (!out.hit[y][xn])
            {
              wrong++;
            }
          }
        }
      }
    }
    REQUIRE(checked > 0);
    REQUIRE(wrong == 0);
  }
}

TEST_CASE("Pixel crosshair: lines of even thickness lie on pixel boundaries", "[xhair]")
{
  /* the center is a pixel boundary: 2 pixels around the column 99/100 */
  beXhairGeom_t g = build(cross(2.0f, 4.0f, 6.0f), 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(hasRect(g, LINES, 99.0f, 90.0f, 2.0f, 6.0f));    /* top: 4 pixels free above the middle */
  REQUIRE(hasRect(g, LINES, 99.0f, 104.0f, 2.0f, 6.0f));   /* bottom */
  REQUIRE(hasRect(g, LINES, 90.0f, 99.0f, 6.0f, 2.0f));    /* left */
  REQUIRE(hasRect(g, LINES, 104.0f, 99.0f, 6.0f, 2.0f));   /* right */

  /* no gap: the lines meet each other */
  g = build(cross(2.0f, 0.0f, 6.0f), 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, LINES, 99.0f, 94.0f, 2.0f, 6.0f));
  REQUIRE(hasRect(g, LINES, 99.0f, 100.0f, 2.0f, 6.0f));
  REQUIRE(hasRect(g, LINES, 94.0f, 99.0f, 6.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 100.0f, 99.0f, 6.0f, 2.0f));

  /* a center off the grid is moved to the boundary at the top left of its pixel */
  g = build(cross(2.0f, 4.0f, 6.0f), 1.0f, 100.75f, 99.25f);
  REQUIRE(hasRect(g, LINES, 99.0f, 89.0f, 2.0f, 6.0f));
  REQUIRE(hasRect(g, LINES, 99.0f, 103.0f, 2.0f, 6.0f));
  REQUIRE(hasRect(g, LINES, 90.0f, 98.0f, 6.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 104.0f, 98.0f, 6.0f, 2.0f));
}

TEST_CASE("Pixel crosshair: lines of odd thickness cover the pixel of the center", "[xhair]")
{
  /* 1 pixel wide: column 100, row 99; the ends stay on the pixel grid */
  beXhairGeom_t g = build(cross(1.0f, 4.0f, 6.0f), 1.0f, 100.25f, 99.75f);
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(hasRect(g, LINES, 100.0f, 89.0f, 1.0f, 6.0f));   /* top: rows 95..98 stay free, 4 of them */
  REQUIRE(hasRect(g, LINES, 100.0f, 104.0f, 1.0f, 6.0f));  /* bottom */
  REQUIRE(hasRect(g, LINES, 90.0f, 99.0f, 6.0f, 1.0f));    /* left: columns 95..99 stay free */
  REQUIRE(hasRect(g, LINES, 105.0f, 99.0f, 6.0f, 1.0f));   /* right */

  /* no gap: the lines run into the pixel of the center */
  g = build(cross(1.0f, 0.0f, 6.0f), 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, LINES, 100.0f, 95.0f, 1.0f, 6.0f));    /* top: rows 95..100, the last is the pixel of the center */
  REQUIRE(hasRect(g, LINES, 100.0f, 100.0f, 1.0f, 6.0f));  /* bottom: rows 100..105 */
  REQUIRE(hasRect(g, LINES, 95.0f, 100.0f, 6.0f, 1.0f));
  REQUIRE(hasRect(g, LINES, 100.0f, 100.0f, 6.0f, 1.0f));

  /* 3 pixels wide, the same rule */
  g = build(cross(3.0f, 2.0f, 5.0f), 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, LINES, 99.0f, 93.0f, 3.0f, 5.0f));     /* top: ends at 100.5 - 2.5 = 98 */
  REQUIRE(hasRect(g, LINES, 99.0f, 103.0f, 3.0f, 5.0f));    /* bottom: starts at 100.5 + 2.5 = 103 */
  REQUIRE(hasRect(g, LINES, 93.0f, 99.0f, 5.0f, 3.0f));
  REQUIRE(hasRect(g, LINES, 103.0f, 99.0f, 5.0f, 3.0f));
}

TEST_CASE("Pixel crosshair: the outline is each line grown on all four sides", "[xhair]")
{
  beXhairStyle_t s = cross(2.0f, 4.0f, 6.0f);
  s.outline = 1.0f;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 4);
  REQUIRE(hasRect(g, OUTLINE, 98.0f, 89.0f, 4.0f, 8.0f));   /* top: one pixel more on every side */
  REQUIRE(hasRect(g, OUTLINE, 98.0f, 103.0f, 4.0f, 8.0f));  /* bottom */
  REQUIRE(hasRect(g, OUTLINE, 89.0f, 98.0f, 8.0f, 4.0f));   /* left */
  REQUIRE(hasRect(g, OUTLINE, 103.0f, 98.0f, 8.0f, 4.0f));  /* right */
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(hasRect(g, LINES, 99.0f, 90.0f, 2.0f, 6.0f));     /* the lines stay where they were */
  wholePixels(g, LINES);                                    /* a cross lies on the pixel grid */

  /* with odd thickness the outline keeps the ends on the pixel grid too */
  s.thickness = 1.0f;
  s.outline = 2.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, OUTLINE, 98.0f, 88.0f, 5.0f, 10.0f));  /* top: 89 - 1, 90 - 2; ends at 100.5 - 2.5 = 98 */
  REQUIRE(hasRect(g, OUTLINE, 98.0f, 103.0f, 5.0f, 10.0f)); /* bottom: starts at 100.5 + 2.5 = 103 */
}

TEST_CASE("Pixel crosshair: the dot is a square as thick as the lines, in a pass of its own", "[xhair]")
{
  beXhairStyle_t s = cross(2.0f, 4.0f, 0.0f);   /* no lines */
  s.dot = 1;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] == 0);
  REQUIRE(g.count[DOT] == 1);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 2.0f, 2.0f));

  /* the outline of the lines is not the one of the dot */
  s.outline = 1.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[DOT_OUTLINE] == 0);

  s.dotOutline = 1.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[DOT_OUTLINE] == 1);
  REQUIRE(hasRect(g, DOT_OUTLINE, 98.0f, 98.0f, 4.0f, 4.0f));
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 2.0f, 2.0f));

  /* odd thickness: on the pixel of the center */
  s.thickness = 1.0f;
  s.dotOutline = 0.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 100.0f, 100.0f, 1.0f, 1.0f));
}

TEST_CASE("Pixel crosshair: a dot of its own size keeps the center of the lines", "[xhair]")
{
  /* 4 pixels: still around the boundary at 100 where the 2 wide lines meet */
  beXhairStyle_t s = cross(2.0f, 4.0f, 6.0f);
  s.dot = 1;
  s.dotSize = 4.0f;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(g.count[DOT] == 1);
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 4.0f, 4.0f));

  /* 3 with lines 2 wide would lie half a pixel off: one more pixel, 4 */
  s.dotSize = 3.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 4.0f, 4.0f));

  /* lines 3 wide cover the pixel of the center: a dot of 2 becomes 3 and sits on it too */
  s.thickness = 3.0f;
  s.dotSize = 2.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));
  s.dotSize = 4.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 5.0f, 5.0f));

  /* the outline of the dot: one more pixel on every side, in a pass of its
     own next to the outline of the lines */
  s = cross(2.0f, 4.0f, 6.0f);
  s.dot = 1;
  s.dotSize = 4.0f;
  s.outline = 1.0f;
  s.dotOutline = 1.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 4);
  REQUIRE(g.count[DOT_OUTLINE] == 1);
  REQUIRE(hasRect(g, DOT_OUTLINE, 97.0f, 97.0f, 6.0f, 6.0f));
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 4.0f, 4.0f));

  /* no size: as thick as the lines */
  s = cross(3.0f, 0.0f, 0.0f);
  s.dot = 1;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));
}

TEST_CASE("Pixel crosshair: a dot shrunk by the distance scale keeps the center of the lines", "[xhair]")
{
  /* the scale with distance gives the dot a fractional size (7 made 60 percent: 4.2);
     it rounds to whole pixels and to the parity of the lines, so it never leaves their center */
  beXhairStyle_t s = cross(3.0f, 0.0f, 0.0f);   /* odd lines: the dot stays odd */
  s.dot = 1;
  s.dotSize = 4.2f;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 5.0f, 5.0f));
  s.dotSize = 2.4f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));
  s.dotSize = 0.6f;                              /* never less than one pixel */
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 100.0f, 100.0f, 1.0f, 1.0f));

  /* even lines on a pixel boundary: the dot stays even */
  s.thickness = 2.0f;
  s.dotSize = 7.2f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 96.0f, 96.0f, 8.0f, 8.0f));
  s.dotSize = 3.6f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 4.0f, 4.0f));
  s.dotSize = 0.6f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 2.0f, 2.0f));
}

TEST_CASE("Pixel crosshair: the dot of an X sits on the pixel of its lines", "[xhair]")
{
  /* the lines of an X meet in the middle of the pixel 100; a dot of odd size sits on it */
  beXhairStyle_t s = cross(2.0f, 4.0f, 6.0f);
  s.shape = BE_XHAIR_X;
  s.dot = 1;
  s.dotSize = 3.0f;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));

  /* 2 wide would straddle the sides of that pixel, whatever the lines: one more pixel */
  s.thickness = 2.0f;
  s.dotSize = 2.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));
  s.thickness = 3.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));

  /* a center off the grid: the pixel that holds it */
  g = build(s, 1.0f, 100.6f, 99.4f);
  REQUIRE(hasRect(g, DOT, 99.0f, 98.0f, 3.0f, 3.0f));
}

TEST_CASE("Pixel crosshair: one unit is a pixel at 1920 and follows the width", "[xhair]")
{
  /* twice the width (3840, or 1920 with r_ext_supersample): everything twice */
  beXhairGeom_t g = build(cross(2.0f, 4.0f, 6.0f), 2.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, LINES, 98.0f, 80.0f, 4.0f, 12.0f));    /* top */
  REQUIRE(hasRect(g, LINES, 98.0f, 108.0f, 4.0f, 12.0f));   /* bottom */
  REQUIRE(hasRect(g, LINES, 80.0f, 98.0f, 12.0f, 4.0f));    /* left */
  REQUIRE(hasRect(g, LINES, 108.0f, 98.0f, 12.0f, 4.0f));   /* right */

  /* a small screen: half a pixel per unit, a set size is at least one pixel */
  g = build(cross(2.0f, 1.0f, 2.0f), 0.5f, 100.0f, 100.0f);
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(hasRect(g, LINES, 100.0f, 98.0f, 1.0f, 1.0f));    /* top: 1 wide, 1 long, 1 free */
  REQUIRE(hasRect(g, LINES, 100.0f, 102.0f, 1.0f, 1.0f));   /* bottom */
  REQUIRE(hasRect(g, LINES, 98.0f, 100.0f, 1.0f, 1.0f));    /* left */
  REQUIRE(hasRect(g, LINES, 102.0f, 100.0f, 1.0f, 1.0f));   /* right */

  /* one and a half: 2 units are 3 pixels, a dot of it sits on the pixel of the center */
  beXhairStyle_t s = cross(2.0f, 0.0f, 0.0f);
  s.dot = 1;
  g = build(s, 1.5f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));
}

/* what the rectangles of a pass cover */
static float coveredBy(const beXhairGeom_t& g, int pass)
{
  float sum = 0.0f;

  for (int i = 0; i < g.count[pass]; i++)
  {
    sum += g.rect[pass][i][2] * g.rect[pass][i][3];
  }
  return sum;
}

TEST_CASE("Pixel crosshair: an X is rows of whole pixels, one rectangle for a row", "[xhair]")
{
  beXhairStyle_t s = cross(2.0f, 4.0f, 6.0f);
  s.shape = BE_XHAIR_X;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] > 0);
  wholePixels(g, LINES);

  for (int i = 0; i < g.count[LINES]; i++)
  {
    const float* r = g.rect[LINES][i];
    REQUIRE(r[3] == 1.0f);            /* one pixel high: r_ext_supersample smooths them like the scene */
    /* centered on a pixel; the arms reach (gap + length) * 0.7071 = 7.07 from it, half a line more,
       and the pixel whose middle lies in the line starts beyond that */
    const float reach = 7.071068f + 1.5f;
    REQUIRE(r[0] >= 100.5f - reach - 1.0f);
    REQUIRE(r[0] + r[2] <= 100.5f + reach + 1.0f);
    REQUIRE(r[1] >= 100.5f - reach - 1.0f);
    REQUIRE(r[1] + r[3] <= 100.5f + reach + 1.0f);
  }

  /* a pixel is drawn when its middle lies in the line: about what the four
     lines enclose, 4 of 6 x 2 pixels, a row being all or nothing */
  REQUIRE(coveredBy(g, LINES) == Catch::Approx(48.0f).margin(6.0f));

  /* four lines of at most nine rows: not more rectangles than rows */
  REQUIRE(g.count[LINES] <= 4 * 10);

  /* long arms are cut into fewer, higher rows: at most BE_XHAIR_MAX_STRIPS per line */
  s.length = 32.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[LINES] <= 4 * BE_XHAIR_MAX_STRIPS);
  REQUIRE(g.count[LINES] > 0);

  /* the outline of an X is rows too */
  s.outline = 1.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] > 0);
  wholePixels(g, OUTLINE);

  /* with r_ext_supersample (a unit of two render pixels) the rows follow the
     render pixels: twice as many, which is what makes the downsampling smooth */
  s = cross(2.0f, 4.0f, 6.0f);
  s.shape = BE_XHAIR_X;
  g = build(s, 1.0f, 100.0f, 100.0f);
  beXhairGeom_t big = build(s, 2.0f, 200.0f, 200.0f);
  wholePixels(big, LINES);
  REQUIRE(big.count[LINES] > g.count[LINES]);

  /* no lines: nothing, even with an outline */
  s.length = 0.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] == 0);
}

TEST_CASE("Pixel crosshair: a long X with a thick outline keeps to a few hundred calls", "[xhair]")
{
  /* the settings the user played on 2026-12-16: lines 3 wide, 25 long, a dot of 7, an outline 4 thick */
  beXhairStyle_t s = cross(3.0f, 13.0f, 25.0f);
  s.shape = BE_XHAIR_X;
  s.outline = 4.0f;
  s.dot = 1;
  s.dotSize = 7.0f;
  beXhairGeom_t g = build(s, 1.0f, 960.0f, 540.0f);
  REQUIRE(g.count[LINES] + g.count[OUTLINE] + g.count[DOT_OUTLINE] + g.count[DOT] <= 260);
  g = build(s, 2.0f, 1920.0f, 1080.0f);
  REQUIRE(g.count[LINES] + g.count[OUTLINE] + g.count[DOT_OUTLINE] + g.count[DOT] <= 520);
}

TEST_CASE("Pixel crosshair: the outline of the lines and the outline of the dot are set apart", "[xhair]")
{
  /* a thick outline around the lines, none around the dot */
  beXhairStyle_t s = cross(2.0f, 4.0f, 6.0f);
  s.dot = 1;
  s.dotSize = 4.0f;
  s.outline = 2.0f;
  beXhairGeom_t g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 4);
  REQUIRE(g.count[DOT_OUTLINE] == 0);
  REQUIRE(hasRect(g, OUTLINE, 97.0f, 88.0f, 6.0f, 10.0f));    /* the top line, two more on every side */
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 4.0f, 4.0f));

  /* none around the lines, a thick one around the dot */
  s.outline = 0.0f;
  s.dotOutline = 3.0f;
  g = build(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[DOT_OUTLINE] == 1);
  REQUIRE(hasRect(g, DOT_OUTLINE, 95.0f, 95.0f, 10.0f, 10.0f));
  REQUIRE(hasRect(g, DOT, 98.0f, 98.0f, 4.0f, 4.0f));
}

TEST_CASE("Pixel crosshair: nothing set draws nothing", "[xhair]")
{
  beXhairGeom_t g = build(cross(2.0f, 4.0f, 0.0f), 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] == 0);

  /* a unit of no size (no screen width known) */
  g = build(cross(2.0f, 4.0f, 6.0f), 0.0f, 100.0f, 100.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] == 0);
}

TEST_CASE("Pixel crosshair: a circle is a ring with the length for its radius, whole pixels", "[xhair]")
{
  /* 20 from the center to the middle of the ring, 2 thick, whole: in the middle of a pixel, like an X */
  beXhairStyle_t s = circle(20.0f, 2.0f, 0.0f, 0.0f);
  beXhairGeom_t g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] > 0);
  wholePixels(g, LINES);
  {
    Cover c;

    c.add(g, LINES);
    /* the area of the ring: pi (21^2 - 19^2) */
    checkRing(c, 19.0f, 21.0f, ringArea(19.0f, 21.0f) - 25.0f, ringArea(19.0f, 21.0f) + 25.0f);
    checkTurn(c, 100);
  }

  /* rows where the ring is flat, columns where it is steep: the top row and the right column,
     six pixels on each side of the pixel of the middle */
  REQUIRE(hasRect(g, LINES, 94.0f, 80.0f, 13.0f, 1.0f));
  REQUIRE(hasRect(g, LINES, 120.0f, 94.0f, 1.0f, 13.0f));

  /* the dot lies on the pixel of the center, as the ring does: 2 wide would straddle its sides */
  s.dot = 1;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));

  /* no length: no ring, the dot only */
  s.length = 0.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[LINES] == 0);
  REQUIRE(g.count[DOT] == 1);

  /* twice the size (r_ext_supersample): rows and columns of render pixels, the same ring four times */
  s.length = 20.0f;
  g = build(s, 2.0f, 2.0f * CX, 2.0f * CY);
  REQUIRE(g.count[LINES] > 0);
  wholePixels(g, LINES);
}

TEST_CASE("Pixel crosshair: the gaps of a circle lie on the diagonals, the gap between the ends of the arcs", "[xhair]")
{
  /* 20 to the middle of the ring, 2 thick, 10 between the ends of the arcs: about two thirds of the ring stay */
  beXhairStyle_t s = circle(20.0f, 2.0f, 10.0f, 0.0f);
  beXhairGeom_t g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] == 0);
  {
    Cover c;

    c.add(g, LINES);
    checkRing(c, 19.0f, 21.0f, ringPart(20.0f, 10.0f) * ringArea(19.0f, 21.0f) - 25.0f,
              ringPart(20.0f, 10.0f) * ringArea(19.0f, 21.0f) + 25.0f);

    /* on the ring: the middle of the right arc and of the top one, not the middle of a gap */
    REQUIRE(c.at(120.5f, 100.5f) == 1);
    REQUIRE(c.at(100.5f, 80.5f) == 1);
    REQUIRE(c.at(100.5f + 14.14f, 100.5f - 14.14f) == 0);

    /* the end of the right arc: half its angle is atan of the tangent (h - gap / 2) / (h + gap / 2) */
    const float k = (sqrt(400.0f - 25.0f) - 5.0f) / (sqrt(400.0f - 25.0f) + 5.0f);
    const float beta = std::atan(k);
    const float near = std::asin(1.0f / 20.0f);    /* one pixel along the ring, as an angle */
    float x;
    float y;

    /* a point of the ring a pixel short of the end is on the arc, one and three pixels past it in the gap */
    x = 100.5f + 20.0f * std::cos(beta - near);
    y = 100.5f - 20.0f * std::sin(beta - near);
    REQUIRE(c.at(x, y) == 1);
    x = 100.5f + 20.0f * std::cos(beta + near);
    y = 100.5f - 20.0f * std::sin(beta + near);
    REQUIRE(c.at(x, y) == 0);
    x = 100.5f + 20.0f * std::cos(beta + 3.0f * near);
    y = 100.5f - 20.0f * std::sin(beta + 3.0f * near);
    REQUIRE(c.at(x, y) == 0);
  }

  /* gaps as wide as a quadrant leaves no arc: the dot only, and no outline either */
  s.outline = 3.0f;
  s.dot = 1;
  s.gap = 30.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[LINES] == 0);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[DOT] == 1);
}

TEST_CASE("Pixel crosshair: the outline of a circle goes around the ring and closes the ends of its arcs", "[xhair]")
{
  beXhairStyle_t s = circle(20.0f, 2.0f, 10.0f, 2.0f);
  beXhairGeom_t g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] > 0);
  wholePixels(g, OUTLINE);
  {
    Cover lines;
    Cover out;

    lines.add(g, LINES);
    out.add(g, OUTLINE);
    checkCover(lines, out);

    /* above the middle: the outline reaches two pixels past the ring outside and inside it */
    REQUIRE(out.at(100.5f, 78.5f) == 1);    /* 22 from the center, the ring ends at 21 */
    REQUIRE(out.at(100.5f, 77.5f) == 0);    /* 23 */
    REQUIRE(out.at(100.5f, 83.5f) == 1);    /* 17, the ring starts at 19 */
    REQUIRE(out.at(100.5f, 84.5f) == 0);    /* 16 */

    /* past the end of the right arc the outline runs on for its thickness: one pixel, not three */
    const float k = (sqrt(400.0f - 25.0f) - 5.0f) / (sqrt(400.0f - 25.0f) + 5.0f);
    const float beta = std::atan(k);
    float x = 100.5f + 20.0f * std::cos(beta + std::asin(1.0f / 20.0f));
    float y = 100.5f - 20.0f * std::sin(beta + std::asin(1.0f / 20.0f));

    REQUIRE(lines.at(x, y) == 0);
    REQUIRE(out.at(x, y) == 1);
    x = 100.5f + 20.0f * std::cos(beta + std::asin(3.0f / 20.0f));
    y = 100.5f - 20.0f * std::sin(beta + std::asin(3.0f / 20.0f));
    REQUIRE(out.at(x, y) == 0);
  }

  /* a whole ring: the outline is a whole ring, two pixels on each side of it */
  s.gap = 0.0f;
  g = build(s, 1.0f, CX, CY);
  {
    Cover lines;
    Cover out;

    lines.add(g, LINES);
    out.add(g, OUTLINE);
    checkCover(lines, out);
    checkRing(out, 17.0f, 23.0f, ringArea(17.0f, 23.0f) - 50.0f, ringArea(17.0f, 23.0f) + 50.0f);
    checkTurn(lines, 100);
    checkTurn(out, 100);
  }
}

TEST_CASE("Pixel crosshair: circles of many sizes keep every pixel of the ring under the outline", "[xhair]")
{
  const float radii[] = { 5.0f, 9.0f, 14.0f, 21.0f };
  const float gaps[] = { 0.0f, 1.0f, 4.0f, 12.0f, 40.0f };
  const float outlines[] = { 0.0f, 1.0f, 3.0f };

  for (float thick = 1.0f; thick <= 4.0f; thick += 3.0f)
  {
    for (float radius : radii)
    {
      for (float gap : gaps)
      {
        for (float o : outlines)
        {
          beXhairStyle_t s = circle(radius, thick, gap, o);
          beXhairGeom_t g = build(s, 1.0f, CX, CY);
          float inner = radius - thick * 0.5f;
          float part = ringPart(radius, gap);
          float area;

          if (inner < 0.0f)
          {
            inner = 0.0f;
          }
          area = part * ringArea(inner, radius + thick * 0.5f);
          if (part == 0.0f)
          {
            /* the gaps take the whole ring */
            REQUIRE(g.count[LINES] == 0);
            REQUIRE(g.count[OUTLINE] == 0);
            continue;
          }
          wholePixels(g, LINES);
          wholePixels(g, OUTLINE);
          if (g.count[LINES] == 0)
          {
            /* arcs too short for a pixel: no outline either */
            REQUIRE(part * ringArea(inner, radius + thick * 0.5f) < 8.0f);
            REQUIRE(g.count[OUTLINE] == 0);
            continue;
          }
          {
            Cover lines;
            Cover out;

            lines.add(g, LINES);
            out.add(g, OUTLINE);
            checkRing(lines, inner, radius + thick * 0.5f, area * 0.7f - 12.0f, area * 1.3f + 12.0f);
            checkTurn(lines, 100);
            if (o > 0.0f)
            {
              float grown = inner > o ? inner - o : 0.0f;
              float whole = ringArea(grown, radius + thick * 0.5f + o);

              checkCover(lines, out);
              /* the outline runs on past the ends of the arcs, up to closing the gaps: from the arcs
                 of its ring to the whole of it */
              checkRing(out, grown, radius + thick * 0.5f + o, part * whole * 0.8f - 10.0f, whole * 1.1f + 10.0f);
              checkTurn(out, 100);
            }
          }
        }
      }
    }
  }
}

TEST_CASE("Pixel crosshair: a square is four corners with the gap in the middle of each side", "[xhair]")
{
  /* the sides 10 from the center, 2 thick, 6 free in the middle of each side: on pixel boundaries */
  beXhairStyle_t s = square(10.0f, 2.0f, 6.0f, 0.0f);
  beXhairGeom_t g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] == 8);
  REQUIRE(hasRect(g, LINES, 89.0f, 89.0f, 8.0f, 2.0f));      /* the top left corner along the top: from the corner up to the gap */
  REQUIRE(hasRect(g, LINES, 89.0f, 91.0f, 2.0f, 6.0f));      /* and down the left side, from the gap to the inner edge of the top */
  REQUIRE(hasRect(g, LINES, 103.0f, 89.0f, 8.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 109.0f, 91.0f, 2.0f, 6.0f));
  REQUIRE(hasRect(g, LINES, 89.0f, 109.0f, 8.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 89.0f, 103.0f, 2.0f, 6.0f));
  REQUIRE(hasRect(g, LINES, 103.0f, 109.0f, 8.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 109.0f, 103.0f, 2.0f, 6.0f));
  wholePixels(g, LINES);

  /* the outline is each side grown on all four sides: one past the end at the gap too */
  s.outline = 1.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] == 8);
  REQUIRE(hasRect(g, OUTLINE, 102.0f, 108.0f, 10.0f, 4.0f));  /* the bottom right corner along the bottom */
  REQUIRE(hasRect(g, OUTLINE, 108.0f, 102.0f, 4.0f, 6.0f));   /* up the right side, up to the outline along the bottom */
  {
    Cover lines;
    Cover out;

    lines.add(g, LINES);
    out.add(g, OUTLINE);
    checkCover(lines, out);
    /* in the gap of the top side: the outline takes one pixel of it on each side, four stay free */
    REQUIRE(out.at(97.5f, 90.5f) == 1);
    REQUIRE(out.at(98.5f, 90.5f) == 0);
    REQUIRE(out.at(101.5f, 90.5f) == 0);
    REQUIRE(out.at(102.5f, 90.5f) == 1);
    checkGrown(lines, out, 1, 80, 122);
  }

  /* no gap: a closed square, and its outline is closed too */
  s.gap = 0.0f;
  g = build(s, 1.0f, CX, CY);
  {
    Cover lines;
    Cover out;

    lines.add(g, LINES);
    out.add(g, OUTLINE);
    checkCover(lines, out);
    REQUIRE(lines.at(99.5f, 90.5f) == 1);
    REQUIRE(lines.at(100.5f, 90.5f) == 1);
    checkGrown(lines, out, 1, 80, 122);
  }

  /* lines 3 thick lie in the middle of a pixel: the ends of the sides stay on the pixel grid,
     the side on the right and below takes the pixel of the middle; a gap of 4 is made 5 */
  s.thickness = 3.0f;
  s.outline = 0.0f;
  s.gap = 4.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(hasRect(g, LINES, 89.0f, 89.0f, 9.0f, 3.0f));      /* from the corner to 2.5 from the center */
  REQUIRE(hasRect(g, LINES, 89.0f, 92.0f, 3.0f, 6.0f));      /* down the left side, from 2.5 below the middle line */
  REQUIRE(hasRect(g, LINES, 103.0f, 89.0f, 9.0f, 3.0f));     /* the top right corner, from 2.5 past the center */
  REQUIRE(hasRect(g, LINES, 109.0f, 92.0f, 3.0f, 6.0f));
  wholePixels(g, LINES);
  s.gap = 0.0f;
  g = build(s, 1.0f, CX, CY);
  {
    Cover lines;

    lines.add(g, LINES);
    /* the middle of each side is drawn once */
    REQUIRE(lines.at(100.5f, 90.5f) == 1);
    REQUIRE(lines.at(100.5f, 110.5f) == 1);
    REQUIRE(lines.at(90.5f, 100.5f) == 1);
    REQUIRE(lines.at(110.5f, 100.5f) == 1);
  }

  /* a gap as wide as the square leaves nothing, and no outline either */
  s.outline = 2.0f;
  s.gap = 24.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[LINES] == 0);
  REQUIRE(g.count[OUTLINE] == 0);

  /* the dot has the center of the sides, a boundary with lines 2 thick */
  s = square(10.0f, 2.0f, 6.0f, 0.0f);
  s.dot = 1;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 2.0f, 2.0f));
}

TEST_CASE("Pixel crosshair: squares of many sizes have their outline grown on every side", "[xhair]")
{
  const float lengths[] = { 4.0f, 9.0f, 16.0f };
  const float gaps[] = { 0.0f, 3.0f, 7.0f, 20.0f, 40.0f };
  const float outlines[] = { 0.0f, 1.0f, 4.0f };

  for (float thick = 1.0f; thick <= 6.0f; thick += 5.0f)
  {
    for (float length : lengths)
    {
      for (float gap : gaps)
      {
        for (float o : outlines)
        {
          beXhairStyle_t s = square(length, thick, gap, o);
          beXhairGeom_t g = build(s, 1.0f, CX, CY);
          int from = (int)(100.0f - length - thick * 0.5f - o - 2.0f);
          int to = (int)(100.0f + length + thick * 0.5f + o + 4.0f);

          wholePixels(g, LINES);
          wholePixels(g, OUTLINE);
          if (o > 0.0f)
          {
            Cover lines;
            Cover out;

            lines.add(g, LINES);
            out.add(g, OUTLINE);
            checkCover(lines, out);
            checkGrown(lines, out, (int)o, from, to);
          }
          /* a gap that reaches past the corners leaves nothing, and no outline either */
          if (squareGap(gap, thick) >= 2.0f * (length + thick * 0.5f))
          {
            REQUIRE(g.count[LINES] == 0);
            REQUIRE(g.count[OUTLINE] == 0);
          }
        }
      }
    }
  }
}

TEST_CASE("Pixel crosshair: a circle and a square keep to a few hundred calls", "[xhair]")
{
  /* the settings of 2026-12-16: lines 3 wide, 25 long, a gap of 13, a dot of 7, an outline 4 thick */
  beXhairStyle_t s = circle(25.0f, 3.0f, 13.0f, 4.0f);
  beXhairGeom_t g;

  s.dot = 1;
  s.dotSize = 7.0f;
  g = build(s, 1.0f, 960.0f, 540.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 140);
  g = build(s, 2.0f, 1920.0f, 1080.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 250);

  /* the square is eight sides and their eight outlines, whatever the size */
  s.shape = BE_XHAIR_SQUARE;
  g = build(s, 1.0f, 960.0f, 540.0f);
  REQUIRE(g.count[OUTLINE] == 8);
  REQUIRE(g.count[LINES] == 8);
  g = build(s, 2.0f, 1920.0f, 1080.0f);
  REQUIRE(g.count[OUTLINE] == 8);
  REQUIRE(g.count[LINES] == 8);

  /* turned by 45 degrees: the circle has two runs in each of its rows and columns where it had one,
     the diamond a row for each pixel of its sides */
  s.shape = BE_XHAIR_CIRCLE;
  s.turn = 1;
  g = build(s, 1.0f, 960.0f, 540.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 210);
  g = build(s, 2.0f, 1920.0f, 1080.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 420);
  /* the diamond is the dearest shape: a row for every pixel of each of its four sides, and a
     thicker band of outline. With an outline 4 thick that is 222 calls at 1920 and 446 with
     r_ext_supersample, with one 1 thick 174 and 350 */
  s.shape = BE_XHAIR_SQUARE;
  g = build(s, 1.0f, 960.0f, 540.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 260);
  g = build(s, 2.0f, 1920.0f, 1080.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 500);
  s.outline = 1.0f;
  g = build(s, 1.0f, 960.0f, 540.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 180);
  g = build(s, 2.0f, 1920.0f, 1080.0f);
  REQUIRE(g.count[OUTLINE] + g.count[LINES] + g.count[DOT_OUTLINE] + g.count[DOT] <= 370);

  /* a circle too large for the list takes rows and columns of several pixels: nothing is dropped,
     so it is still the same after a quarter turn around 540.5, 540.5 */
  s = circle(400.0f, 20.0f, 60.0f, 20.0f);
  g = build(s, 1.0f, 540.0f, 540.0f);
  REQUIRE(g.count[LINES] > 0);
  REQUIRE(g.count[OUTLINE] > 0);
  REQUIRE(g.count[LINES] < BE_XHAIR_MAX_RECTS);
  REQUIRE(g.count[OUTLINE] < BE_XHAIR_MAX_RECTS);
  int turned = 0;
  for (int pass = 0; pass < BE_XHAIR_PASSES; pass++)
  {
    for (int i = 0; i < g.count[pass]; i++)
    {
      const float* r = g.rect[pass][i];

      turned += hasRect(g, pass, 1081.0f - r[1] - r[3], r[0], r[3], r[2]) ? 1 : 0;
    }
  }
  REQUIRE(turned == g.count[OUTLINE] + g.count[LINES]);
}

TEST_CASE("Pixel crosshair: a circle turned by 45 degrees has its gaps on the middle lines", "[xhair]")
{
  /* 20 to the middle of the ring, 2 thick, 10 between the ends of the arcs, turned: the arcs lie around the diagonals */
  beXhairStyle_t s = circle(20.0f, 2.0f, 10.0f, 0.0f);
  s.turn = 1;
  beXhairGeom_t g = build(s, 1.0f, CX, CY);
  float part = ringPart(20.0f, 10.0f) * ringArea(19.0f, 21.0f);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] > 0);
  wholePixels(g, LINES);
  {
    Cover c;

    c.add(g, LINES);
    /* the same part of the ring as before the turn */
    checkRing(c, 19.0f, 21.0f, part - 25.0f, part + 25.0f);
    checkTurn(c, 100);
    checkMirror(c, 100);
    /* on the ring: the middle of an arc on a diagonal is drawn; the middle of the right arc and of the top one, where they were before the turn, are free */
    REQUIRE(c.at(100.5f + 14.14f, 100.5f - 14.14f) == 1);
    REQUIRE(c.at(120.5f, 100.5f) == 0);
    REQUIRE(c.at(100.5f, 80.5f) == 0);
  }

  /* a whole ring is the same turned: no gap to move */
  s.gap = 0.0f;
  g = build(s, 1.0f, CX, CY);
  {
    Cover turned;
    Cover plain;

    turned.add(g, LINES);
    s.turn = 0;
    g = build(s, 1.0f, CX, CY);
    plain.add(g, LINES);
    checkRing(turned, 19.0f, 21.0f, ringArea(19.0f, 21.0f) - 25.0f, ringArea(19.0f, 21.0f) + 25.0f);
    REQUIRE(pixels(turned) == pixels(plain));
  }

  /* the outline closes the ends of the arcs: one pixel along the ring past the end of an arc it is there, three pixels past it not */
  s.turn = 1;
  s.gap = 10.0f;
  s.outline = 2.0f;
  g = build(s, 1.0f, CX, CY);
  {
    Cover lines;
    Cover out;

    lines.add(g, LINES);
    out.add(g, OUTLINE);
    checkCover(lines, out);
    checkTurn(out, 100);
    checkMirror(out, 100);
    /* the lower right arc starts as far from the middle line as the gap is wide: the angle of the half gap, less a pixel or three */
    const float gapHalf = std::asin(5.0f / 20.0f);
    const float near = std::asin(1.0f / 20.0f);
    float x = 100.5f + 20.0f * std::cos(gapHalf - near);
    float y = 100.5f - 20.0f * std::sin(gapHalf - near);

    REQUIRE(lines.at(x, y) == 0);
    REQUIRE(out.at(x, y) == 1);
    x = 100.5f + 20.0f * std::cos(gapHalf - 3.0f * near);
    y = 100.5f - 20.0f * std::sin(gapHalf - 3.0f * near);
    REQUIRE(out.at(x, y) == 0);
  }
}

TEST_CASE("Pixel crosshair: a square turned by 45 degrees is a diamond with its corners on the middle lines", "[xhair]")
{
  /* the corners 12 from the center, the sides 2 thick, 6 free in the middle of each side */
  beXhairStyle_t s = square(12.0f, 2.0f, 6.0f, 0.0f);
  s.turn = 1;
  beXhairGeom_t g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] == 0);
  REQUIRE(g.count[LINES] > 0);
  wholePixels(g, LINES);
  {
    Cover c;

    c.add(g, LINES);
    /* the corners, in the middle of a pixel as the lines of an X: each drawn once */
    REQUIRE(c.at(100.5f, 88.5f) == 1);      /* above */
    REQUIRE(c.at(112.5f, 100.5f) == 1);     /* right */
    REQUIRE(c.at(100.5f, 112.5f) == 1);     /* below */
    REQUIRE(c.at(88.5f, 100.5f) == 1);      /* left */
    REQUIRE(c.at(100.5f, 100.5f) == 0);     /* the middle stays free */
    /* the side from the top corner to the right one: its middle is the gap, past the gap it is drawn */
    REQUIRE(c.at(106.5f, 94.5f) == 0);
    REQUIRE(c.at(109.5f, 97.5f) == 1);
    checkTurn(c, 100);
    checkMirror(c, 100);
  }

  /* the outline is the diamond grown on all four sides: the corners further out on the middle lines, the gap narrower */
  s.outline = 1.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[OUTLINE] > 0);
  wholePixels(g, OUTLINE);
  {
    Cover lines;
    Cover out;

    lines.add(g, LINES);
    out.add(g, OUTLINE);
    checkCover(lines, out);
    checkTurn(out, 100);
    checkMirror(out, 100);
    /* above the top corner: the side 4 wide ends 2.83 beyond the corner at 12: the row 14 from
       the center, not the row 15 (the corner itself does not move) */
    REQUIRE(out.at(100.5f, 86.5f) == 1);
    REQUIRE(out.at(100.5f, 85.5f) == 0);
    /* across the side, away from the gap: the layers of the outline on both sides of the lines, the lines in the middle */
    REQUIRE(lines.at(109.5f, 97.5f) == 1);      /* 9 and 3 from the middle lines: the middle of the side */
    REQUIRE(lines.at(108.5f, 97.5f) == 1);
    REQUIRE(lines.at(110.5f, 97.5f) == 1);
    REQUIRE(lines.at(107.5f, 97.5f) == 0);      /* inside */
    REQUIRE(out.at(107.5f, 97.5f) == 1);
    REQUIRE(lines.at(111.5f, 97.5f) == 0);      /* outside */
    REQUIRE(out.at(111.5f, 97.5f) == 1);
    checkDiamondOutline(lines, out, 12.0f, 2.0f, 1.0f, 6.0f);
    /* the gap lost its two ends to the outline: its middle stays free, a pixel towards the corner is outline, no lines */
    REQUIRE(out.at(106.5f, 94.5f) == 0);
    REQUIRE(out.at(108.5f, 95.5f) == 1);
    REQUIRE(lines.at(108.5f, 95.5f) == 0);
  }

  /* no gap: a closed diamond, the middle of each side drawn */
  s.gap = 0.0f;
  s.outline = 0.0f;
  g = build(s, 1.0f, CX, CY);
  {
    Cover c;

    c.add(g, LINES);
    checkTurn(c, 100);
    checkMirror(c, 100);
    REQUIRE(c.at(106.5f, 94.5f) == 1);
  }

  /* a gap that takes the whole side leaves nothing, and no outline either */
  s.outline = 2.0f;
  s.gap = 40.0f;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(g.count[LINES] == 0);
  REQUIRE(g.count[OUTLINE] == 0);

  /* the dot lies in the middle of the pixel of the center, as the lines of an X */
  s = square(12.0f, 2.0f, 6.0f, 0.0f);
  s.turn = 1;
  s.dot = 1;
  g = build(s, 1.0f, CX, CY);
  REQUIRE(hasRect(g, DOT, 99.0f, 99.0f, 3.0f, 3.0f));
}

TEST_CASE("Pixel crosshair: turned circles and diamonds of many sizes keep whole pixels and their symmetry", "[xhair]")
{
  const float sizes[] = { 5.0f, 9.0f, 14.0f, 21.0f };
  const float gaps[] = { 0.0f, 3.0f, 8.0f, 20.0f };
  const float outlines[] = { 0.0f, 1.0f, 3.0f };

  for (float thick = 1.0f; thick <= 4.0f; thick += 3.0f)
  {
    for (float size : sizes)
    {
      for (float gap : gaps)
      {
        for (float o : outlines)
        {
          /* the circle turned: the same part of the ring as before the turn */
          beXhairStyle_t s = circle(size, thick, gap, o);
          beXhairGeom_t g;
          float part = ringPart(size, gap);
          float inner = size - thick * 0.5f;

          (void)part;
          s.turn = 1;
          g = build(s, 1.0f, CX, CY);
          if (inner < 0.0f)
          {
            inner = 0.0f;
          }
          if (gap >= size * 1.41421356f || g.count[LINES] == 0)
          {
            /* the gaps take the whole ring, or leave arcs too short for a pixel */
            REQUIRE(g.count[LINES] == 0);
            REQUIRE(g.count[OUTLINE] == 0);
          }
          else
          {
            float area = part * ringArea(inner, size + thick * 0.5f);

            REQUIRE(g.count[LINES] > 0);
            wholePixels(g, LINES);
            wholePixels(g, OUTLINE);
            {
              Cover lines;
              Cover out;

              lines.add(g, LINES);
              out.add(g, OUTLINE);
              checkRing(lines, inner, size + thick * 0.5f, area * 0.7f - 12.0f, area * 1.3f + 12.0f);
              checkTurn(lines, 100);
              checkMirror(lines, 100);
              if (o > 0.0f)
              {
                checkCover(lines, out);
                checkTurn(out, 100);
                checkMirror(out, 100);
              }
            }
          }

          /* the diamond: the first row past the gap lies within the corner's reach, or the gap takes the side */
          s = square(size, thick, gap, o);
          s.turn = 1;
          g = build(s, 1.0f, CX, CY);
          if ((float)((int)floor(gap * 0.70710678f) + (gap > 0.0f ? 1 : 0)) > size + thick * 0.70710678f)
          {
            REQUIRE(g.count[LINES] == 0);
            REQUIRE(g.count[OUTLINE] == 0);
            continue;
          }
          REQUIRE(g.count[LINES] > 0);
          wholePixels(g, LINES);
          wholePixels(g, OUTLINE);
          {
            Cover lines;
            Cover out;

            lines.add(g, LINES);
            out.add(g, OUTLINE);
            checkTurn(lines, 100);
            checkMirror(lines, 100);
            if (o > 0.0f)
            {
              checkCover(lines, out);
              checkTurn(out, 100);
              checkMirror(out, 100);
              checkDiamondOutline(lines, out, size, thick, o, gap);
            }
          }
        }
      }
    }
  }
}
