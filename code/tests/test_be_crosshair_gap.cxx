#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstring>

/* the builder takes sin, sqrt and floor from q_shared.h, which this test does not include */
using std::floor;
using std::sin;
using std::sqrt;

#include <be_ui/shared/be_crosshair_px.h>

/* The gap of the custom crosshair as a share of its size (BE_XhairGapShare). The game and the menu
   call it once they have the shape, the turn and the size of the style; the builder itself keeps
   taking the gap in units of its own, as before (test_be_crosshair_px.cxx). The size is the whole
   reach of the crosshair for every shape, and the gap the share of it, from 0 to 1, that stays
   empty in the middle. */

namespace
{
  const int OUTLINE = BE_XHAIR_OUTLINE;
  const int DOT_OUTLINE = BE_XHAIR_DOT_OUTLINE;
  const int LINES = BE_XHAIR_LINES;
  const int DOT = BE_XHAIR_DOT;

  const float K = 0.70710678f;          /* the sine of 45 degrees, the root of the half */
  const float Q = 0.78539816f;          /* 45 degrees */

  /* a shape with its lines thick, and nothing else yet: the share fills in the gap and the length */
  beXhairStyle_t style(int shape, int turn, float thick)
  {
    beXhairStyle_t s;

    s.shape = shape;
    s.turn = turn;
    s.thickness = thick;
    s.gap = 0.0f;
    s.length = 0.0f;
    s.dot = 0;
    s.dotSize = 0.0f;
    s.outline = 0.0f;
    s.dotOutline = 0.0f;
    return s;
  }

  /* what the game draws: the lists stay inside the table and hold only visible whole pixels */
  beXhairGeom_t draw(const beXhairStyle_t& s, float unit, float cx, float cy)
  {
    beXhairGeom_t g;

    BE_XhairBuild(&s, unit, cx, cy, &g);
    REQUIRE(g.full == 0);
    for (int pass = 0; pass < BE_XHAIR_PASSES; pass++)
    {
      REQUIRE(g.count[pass] >= 0);
      REQUIRE(g.count[pass] <= BE_XHAIR_MAX_RECTS);
      for (int i = 0; i < g.count[pass]; i++)
      {
        const float* r = g.rect[pass][i];

        REQUIRE(r[2] >= 1.0f);
        REQUIRE(r[3] >= 1.0f);
        REQUIRE(r[2] == floor(r[2]));
        REQUIRE(r[3] == floor(r[3]));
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

  /* how many rectangles cover each pixel, in a window of 256 pixels around 100, 100 */
  class Cover
  {
  public:
    Cover()
    {
      memset(hit, 0, sizeof(hit));
      outside = 0;
    }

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
      REQUIRE(outside == 0);
    }

    /* whether the pixel holding the point is covered */
    bool at(float x, float y) const
    {
      int px = (int)floor(x);
      int py = (int)floor(y);

      REQUIRE(px >= 0);
      REQUIRE(py >= 0);
      REQUIRE(px < N);
      REQUIRE(py < N);
      return hit[py][px] != 0;
    }

    /* pixels covered at least once */
    int pixels() const
    {
      int n = 0;

      for (int y = 0; y < N; y++)
      {
        for (int x = 0; x < N; x++)
        {
          n += hit[y][x] ? 1 : 0;
        }
      }
      return n;
    }

    static const int N = 256;
    unsigned char hit[N][N];
    int outside;
  };
}

TEST_CASE("Pixel crosshair: the gap is a share of the size, the same share for every shape", "[xhair]")
{
  beXhairStyle_t s;

  /* half of the size stays empty: the lines start in the middle of their reach and end at the size */
  s = style(BE_XHAIR_CROSS, 0, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(12.0f).margin(0.001f));
  REQUIRE(s.length == Catch::Approx(12.0f).margin(0.001f));
  s = style(BE_XHAIR_X, 1, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(12.0f).margin(0.001f));
  REQUIRE(s.length == Catch::Approx(12.0f).margin(0.001f));

  /* a square: the empty middle of each side, a side being twice the size long; the size stays */
  s = style(BE_XHAIR_SQUARE, 0, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(24.0f).margin(0.001f));
  REQUIRE(s.length == Catch::Approx(24.0f).margin(0.001f));

  /* a diamond: the same on each of its sides, a side being the size times the root of 2 */
  s = style(BE_XHAIR_SQUARE, 1, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(24.0f * K).margin(0.01f));
  REQUIRE(s.length == Catch::Approx(24.0f).margin(0.001f));

  /* a ring, turned or not: the chord between the ends of the arcs around a gap that takes half of
     a quarter of the ring, 45 degrees of the 90: twice the radius times the sine of 22.5 degrees */
  s = style(BE_XHAIR_CIRCLE, 0, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(48.0f * (float)sin(0.5f * Q)).margin(0.01f));
  REQUIRE(s.gap == Catch::Approx(18.37f).margin(0.02f));
  REQUIRE(s.length == Catch::Approx(24.0f).margin(0.001f));
  s = style(BE_XHAIR_CIRCLE, 1, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(48.0f * (float)sin(0.5f * Q)).margin(0.01f));

  /* another size: the same shares of it */
  s = style(BE_XHAIR_CROSS, 0, 2.0f);
  BE_XhairGapShare(&s, 100.0f, 0.5f);
  REQUIRE(s.gap == Catch::Approx(50.0f).margin(0.001f));
  REQUIRE(s.length == Catch::Approx(50.0f).margin(0.001f));
  s = style(BE_XHAIR_SQUARE, 0, 2.0f);
  BE_XhairGapShare(&s, 100.0f, 0.25f);
  REQUIRE(s.gap == Catch::Approx(50.0f).margin(0.001f));
}

TEST_CASE("Pixel crosshair: no gap is the whole crosshair, a gap of 1 leaves the dot alone", "[xhair]")
{
  const int shapes[][2] = {
    { BE_XHAIR_CROSS, 0 }, { BE_XHAIR_X, 1 }, { BE_XHAIR_CIRCLE, 0 },
    { BE_XHAIR_CIRCLE, 1 }, { BE_XHAIR_SQUARE, 0 }, { BE_XHAIR_SQUARE, 1 }
  };
  const int count = (int)(sizeof(shapes) / sizeof(shapes[0]));

  for (int n = 0; n < count; n++)
  {
    beXhairStyle_t s = style(shapes[n][0], shapes[n][1], 3.0f);

    /* 0: the lines meet in the center, the ring is whole, the square closed; less than 0 is 0 */
    BE_XhairGapShare(&s, 24.0f, -0.2f);
    REQUIRE(s.gap == 0.0f);
    REQUIRE(s.length == Catch::Approx(24.0f).margin(0.001f));
    {
      beXhairGeom_t g = draw(s, 1.0f, 100.0f, 100.0f);

      REQUIRE(g.count[LINES] > 0);
    }

    /* 1: nothing of the lines, with or without an outline; more than 1 is 1 */
    s.outline = 1.0f;
    BE_XhairGapShare(&s, 24.0f, 1.5f);
    REQUIRE(s.gap == Catch::Approx(24.0f).margin(0.001f));
    REQUIRE(s.length == 0.0f);
    {
      beXhairGeom_t g = draw(s, 1.0f, 100.0f, 100.0f);

      REQUIRE(g.count[LINES] == 0);
      REQUIRE(g.count[OUTLINE] == 0);
    }

    /* and with a dot of its own with an outline: the dot and its frame, nothing else */
    s.dot = 1;
    s.dotSize = 4.0f;
    s.dotOutline = 1.0f;
    {
      beXhairGeom_t g = draw(s, 1.0f, 100.0f, 100.0f);

      REQUIRE(g.count[LINES] == 0);
      REQUIRE(g.count[OUTLINE] == 0);
      REQUIRE(g.count[DOT] == 1);
      REQUIRE(g.count[DOT_OUTLINE] == 4);
    }
  }

  /* no size: nothing to take a share of */
  beXhairStyle_t s = style(BE_XHAIR_CROSS, 0, 2.0f);
  BE_XhairGapShare(&s, 0.0f, 0.5f);
  REQUIRE(s.gap == 0.0f);
  REQUIRE(s.length == 0.0f);
}

TEST_CASE("Pixel crosshair: the size is the whole reach of the lines, whatever the gap", "[xhair]")
{
  /* lines 2 wide, the size 24: the cross reaches from 76 to 124, and the gap takes its share out
     of that, from the center */
  beXhairStyle_t s = style(BE_XHAIR_CROSS, 0, 2.0f);

  BE_XhairGapShare(&s, 24.0f, 0.0f);
  beXhairGeom_t g = draw(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(hasRect(g, LINES, 99.0f, 76.0f, 2.0f, 24.0f));     /* top: from 24 above the middle into it */
  REQUIRE(hasRect(g, LINES, 99.0f, 100.0f, 2.0f, 24.0f));    /* bottom */
  REQUIRE(hasRect(g, LINES, 76.0f, 99.0f, 24.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 100.0f, 99.0f, 24.0f, 2.0f));

  BE_XhairGapShare(&s, 24.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(g.count[LINES] == 4);
  REQUIRE(hasRect(g, LINES, 99.0f, 76.0f, 2.0f, 12.0f));     /* top: 12 free in the middle, 12 of line */
  REQUIRE(hasRect(g, LINES, 99.0f, 112.0f, 2.0f, 12.0f));    /* bottom */
  REQUIRE(hasRect(g, LINES, 76.0f, 99.0f, 12.0f, 2.0f));
  REQUIRE(hasRect(g, LINES, 112.0f, 99.0f, 12.0f, 2.0f));

  /* a fifth, one step of the slider: 4.8 of the size, 5 pixels; the lines still end where they did */
  BE_XhairGapShare(&s, 24.0f, 0.2f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  REQUIRE(hasRect(g, LINES, 99.0f, 76.0f, 2.0f, 19.0f));
  REQUIRE(hasRect(g, LINES, 99.0f, 105.0f, 2.0f, 19.0f));
}

TEST_CASE("Pixel crosshair: the gap takes the same share of a cross, a square, an X and a diamond", "[xhair]")
{
  /* the size 24, half of it free in the middle: the arms of the cross and the corners of the square
     are the same lines, 2 wide, in the middle of a pixel boundary at 100 */
  beXhairStyle_t s = style(BE_XHAIR_CROSS, 0, 2.0f);
  beXhairGeom_t g;
  Cover cross;
  Cover square;
  Cover x;

  BE_XhairGapShare(&s, 24.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  cross.add(g, LINES);
  REQUIRE(cross.at(99.5f, 80.5f));      /* the top arm: from 12 above the middle out to the size */
  REQUIRE(cross.at(80.5f, 99.5f));      /* the left arm */
  REQUIRE(!cross.at(99.5f, 99.5f));     /* the middle free */
  REQUIRE(!cross.at(99.5f, 89.5f));     /* and 12 around it: the line starts at 88 */
  REQUIRE(!cross.at(99.5f, 75.5f));     /* nothing beyond the size */
  REQUIRE(!cross.at(89.5f, 80.5f));     /* no corner */

  s = style(BE_XHAIR_SQUARE, 0, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  square.add(g, LINES);
  REQUIRE(square.at(80.5f, 76.5f));     /* the top side, its left half */
  REQUIRE(square.at(75.5f, 80.5f));     /* the left side, its top half */
  REQUIRE(square.at(75.5f, 75.5f));     /* the corner joins them */
  REQUIRE(!square.at(99.5f, 76.5f));    /* the middle half of the top side free: from 88 to 112 */
  REQUIRE(!square.at(75.5f, 99.5f));
  REQUIRE(square.at(87.5f, 76.5f));
  REQUIRE(!square.at(88.5f, 76.5f));
  /* the square is the cross with its arms joined in corners: twice its pixels */
  REQUIRE(cross.pixels() == 96);
  REQUIRE(square.pixels() == 2 * cross.pixels());

  /* an X: the same on the diagonals, from 12 along the middle lines out to the size */
  s = style(BE_XHAIR_X, 1, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  x.add(g, LINES);
  REQUIRE(x.at(110.5f, 110.5f));        /* 10 and 10 from the middle: on the line, past its start at 8.5 */
  REQUIRE(x.at(116.5f, 116.5f));
  REQUIRE(!x.at(104.5f, 104.5f));       /* 4 and 4: in the gap */
  REQUIRE(!x.at(100.5f, 100.5f));
  REQUIRE(!x.at(119.5f, 119.5f));       /* past the end, 17 from the middle on each of the middle lines */

  /* a diamond of the size 24: the middle half of each side free */
  s = style(BE_XHAIR_SQUARE, 1, 2.0f);
  BE_XhairGapShare(&s, 24.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  {
    Cover diamond;

    diamond.add(g, LINES);
    REQUIRE(diamond.at(100.5f, 76.5f));       /* the top corner */
    REQUIRE(diamond.at(104.5f, 81.5f));       /* 6 from it down the side towards the right corner */
    REQUIRE(!diamond.at(112.5f, 88.5f));      /* the middle of that side */
    REQUIRE(!diamond.at(100.5f, 100.5f));
  }
  /* without a gap the middle of that side is drawn */
  BE_XhairGapShare(&s, 24.0f, 0.0f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  {
    Cover diamond;

    diamond.add(g, LINES);
    REQUIRE(diamond.at(112.5f, 88.5f));
  }
}

TEST_CASE("Pixel crosshair: the gap takes the same share of a ring, turned or not", "[xhair]")
{
  /* a ring of the radius 60, 2 thick: a quarter of it is 90 degrees. Half of each quarter free:
     arcs of 45 degrees around the middle lines, gaps of 45 degrees around the diagonals */
  beXhairStyle_t s = style(BE_XHAIR_CIRCLE, 0, 2.0f);
  beXhairGeom_t g;
  Cover whole;
  Cover half;

  BE_XhairGapShare(&s, 60.0f, 0.0f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  whole.add(g, LINES);

  BE_XhairGapShare(&s, 60.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  half.add(g, LINES);
  /* a point of the ring at an angle, counted from the right against the clock: the arcs lie within
     22.5 degrees of the middle lines, the gaps within 22.5 degrees of the diagonals */
  {
    const float angles[] = { 0.0f, 20.0f, 30.0f, 45.0f, 60.0f, 80.0f, 90.0f, 190.0f, 225.0f, 270.0f };
    const bool drawn[] = { true, true, false, false, false, true, true, true, false, true };

    for (int n = 0; n < (int)(sizeof(angles) / sizeof(angles[0])); n++)
    {
      float a = angles[n] * 0.017453292f;
      float x = 100.5f + 60.0f * std::cos(a);
      float y = 100.5f - 60.0f * std::sin(a);

      REQUIRE(whole.at(x, y));
      REQUIRE(half.at(x, y) == drawn[n]);
    }
  }
  /* about half of the ring is left */
  REQUIRE(half.pixels() > whole.pixels() * 0.4f);
  REQUIRE(half.pixels() < whole.pixels() * 0.6f);

  /* turned: the arcs around the diagonals, the gaps on the middle lines */
  s = style(BE_XHAIR_CIRCLE, 1, 2.0f);
  BE_XhairGapShare(&s, 60.0f, 0.5f);
  g = draw(s, 1.0f, 100.0f, 100.0f);
  {
    Cover turned;

    turned.add(g, LINES);
    REQUIRE(!turned.at(160.5f, 100.5f));                      /* the right: a gap now */
    REQUIRE(turned.at(100.5f + 60.0f * K, 100.5f - 60.0f * K));   /* the diagonal: an arc */
    REQUIRE(!turned.at(100.5f, 40.5f));                       /* the top: a gap */
  }
}
