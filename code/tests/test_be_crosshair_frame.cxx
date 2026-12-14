#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstring>

/* the builder takes sin, sqrt and floor from q_shared.h, which this test does not include */
using std::floor;
using std::sin;
using std::sqrt;

#include <be_ui/shared/be_crosshair_px.h>

/* The outline of the custom crosshair as the game draws it (BE_XhairBuild): a frame around the lines
   and around the dot, with nothing of it under them. The outline solid under the lines
   (BE_XhairBuildSolid, the tests of test_be_crosshair_px.cxx) is what the frame with the lines has
   to cover. */

namespace
{
  const int OUTLINE = BE_XHAIR_OUTLINE;
  const int DOT_OUTLINE = BE_XHAIR_DOT_OUTLINE;
  const int LINES = BE_XHAIR_LINES;
  const int DOT = BE_XHAIR_DOT;

  /* the circle and the square around 100.25, 100.75 */
  const float CX = 100.25f;
  const float CY = 100.75f;

  /* a shape (BE_XHAIR_CROSS, X, CIRCLE, SQUARE; turn: an X, the gaps of a circle on the middle
     lines, a diamond) with its lines thick, gap from the center, length, the outline of the lines,
     and the dot with its size and its outline, in units */
  beXhairStyle_t style(int shape, int turn, float thick, float gap, float length, float outline, int dot, float dotSize, float dotOutline)
  {
    beXhairStyle_t s;

    s.shape = shape;
    s.turn = turn;
    s.thickness = thick;
    s.gap = gap;
    s.length = length;
    s.outline = outline;
    s.dot = dot;
    s.dotSize = dotSize;
    s.dotOutline = dotOutline;
    return s;
  }

  /* what the game draws: the outlines as frames. The lists stay inside the table, hold only
     visible whole pixels and lose nothing */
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

  /* the same crosshair with its outlines solid under the lines and under the dot */
  beXhairGeom_t solid(const beXhairStyle_t& s, float unit, float cx, float cy)
  {
    beXhairGeom_t g;

    BE_XhairBuildSolid(&s, unit, cx, cy, &g);
    return g;
  }

  /* the draw calls of a built crosshair: a rectangle each, and a color for each pass that has any */
  static int calls(const beXhairGeom_t& g)
  {
    int n = 0;

    for (int pass = 0; pass < BE_XHAIR_PASSES; pass++)
    {
      n += g.count[pass] + (g.count[pass] ? 1 : 0);
    }
    return n;
  }

  /* whether a pass holds a rectangle of exactly these place and size */
  static bool hasRect(const beXhairGeom_t& g, int pass, float x, float y, float w, float h)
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

    /* how many rectangles cover the pixel holding the point; -1 outside the window */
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

    /* pixels covered more than once */
    int twice() const
    {
      int n = 0;

      for (int y = 0; y < N; y++)
      {
        for (int x = 0; x < N; x++)
        {
          n += hit[y][x] > 1 ? 1 : 0;
        }
      }
      return n;
    }

    static const int N = 256;
    unsigned char hit[N][N];
    int outside;
  };

  /* two covers cover the same pixels (the solid outline lies under the lines and the frame does
     not: how many rectangles cover a pixel is not compared) */
  static void checkSame(const Cover& a, const Cover& b)
  {
    int wrong = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        wrong += (a.hit[y][x] != 0) != (b.hit[y][x] != 0) ? 1 : 0;
      }
    }
    REQUIRE(wrong == 0);
  }

  /* no pixel of the one lies under the other */
  static void checkApart(const Cover& a, const Cover& b)
  {
    int both = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        both += a.hit[y][x] && b.hit[y][x] ? 1 : 0;
      }
    }
    REQUIRE(both == 0);
  }

  /* the same after a quarter turn around the middle of the pixel 100, 100 */
  static void checkTurn(const Cover& c)
  {
    int wrong = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        int tx = 200 - y;
        int ty = x;
        int image = (tx >= 0 && ty >= 0 && tx < Cover::N && ty < Cover::N) ? c.hit[ty][tx] : 0;

        wrong += c.hit[y][x] != image ? 1 : 0;
      }
    }
    REQUIRE(wrong == 0);
  }

  /* the same after a mirror in the vertical middle line of the crosshair: axis is twice its
     position in pixels, 200 through the middle of the pixel 100, 199 along its side */
  static void checkMirror(const Cover& c, int axis)
  {
    int wrong = 0;

    for (int y = 0; y < Cover::N; y++)
    {
      for (int x = 0; x < Cover::N; x++)
      {
        int mx = axis - x;
        int image = (mx >= 0 && mx < Cover::N) ? c.hit[y][mx] : 0;

        wrong += c.hit[y][x] != image ? 1 : 0;
      }
    }
    REQUIRE(wrong == 0);
  }

  /* the six shapes: a cross, an X, a circle, a circle turned, a square, a diamond */
  const int shapes[][2] = {
    { BE_XHAIR_CROSS, 0 }, { BE_XHAIR_X, 1 }, { BE_XHAIR_CIRCLE, 0 },
    { BE_XHAIR_CIRCLE, 1 }, { BE_XHAIR_SQUARE, 0 }, { BE_XHAIR_SQUARE, 1 }
  };
  const int shapeCount = (int)(sizeof(shapes) / sizeof(shapes[0]));

  /* lines 1 to 4 wide, and 10, 20 and 32: the thickness slider goes up to 32, and with lines thick
     against the gap the bands of an X reach over the middle of the center */
  const float thick[] = { 1.0f, 2.0f, 3.0f, 4.0f, 10.0f, 20.0f, 32.0f };
  const float gaps[] = { 0.0f, 2.0f, 5.0f, 12.0f };
  const float lengths[] = { 5.0f, 9.0f, 16.0f };
  const float outlines[] = { 1.0f, 2.0f, 4.0f };
}

TEST_CASE("Pixel crosshair: the outline is a frame around the lines, and none of it lies under them", "[xhair]")
{
  int frames = 0;     /* styles with lines and a frame */
  int empty = 0;      /* styles whose gap took their lines */

  for (int n = 0; n < shapeCount; n++)
  {
    for (float t : thick)
    {
      for (float gap : gaps)
      {
        for (float length : lengths)
        {
          for (float o : outlines)
          {
            beXhairStyle_t s = style(shapes[n][0], shapes[n][1], t, gap, length, o, 0, 0.0f, 0.0f);
            beXhairGeom_t h = draw(s, 1.0f, CX, CY);
            beXhairGeom_t so = solid(s, 1.0f, CX, CY);
            Cover frame;
            Cover lines;
            Cover whole;
            Cover solidLines;
            Cover solidWhole;

            if (h.count[LINES] == 0 || so.count[LINES] == 0)
            {
              /* the gap took the lines, in both builds: nothing to put a frame around */
              REQUIRE(h.count[LINES] == 0);
              REQUIRE(so.count[LINES] == 0);
              REQUIRE(h.count[OUTLINE] == 0);
              REQUIRE(so.count[OUTLINE] == 0);
              empty++;
              continue;
            }
            REQUIRE(h.count[OUTLINE] > 0);
            frame.add(h, OUTLINE);
            lines.add(h, LINES);
            whole.add(h, OUTLINE);
            whole.add(h, LINES);
            solidLines.add(so, LINES);
            solidWhole.add(so, OUTLINE);
            solidWhole.add(so, LINES);

            /* the frame with the lines is the outline as it was when it lay under them, the lines are where they were */
            checkSame(whole, solidWhole);
            checkSame(lines, solidLines);
            /* nothing lies under the lines, and no pixel of the frame is drawn twice */
            checkApart(frame, lines);
            REQUIRE(frame.twice() == 0);
            REQUIRE(frame.pixels() + lines.pixels() == solidWhole.pixels());
            frames++;
          }
        }
      }
    }
  }
  /* every style was one or the other, and all but a few had lines: the lengths are longer than the
     gaps are wide, only the circles, the diamonds and the squares of the size 5 lose them */
  REQUIRE(frames + empty == shapeCount * 7 * 4 * 3 * 3);
  REQUIRE(frames > shapeCount * 6 * 4 * 3 * 3);
}

TEST_CASE("Pixel crosshair: the frame of the dot lies around the dot, over nothing drawn before it", "[xhair]")
{
  const float sizes[] = { 0.0f, 3.0f, 6.0f };
  const float dotOutlines[] = { 1.0f, 2.0f };
  const float near[] = { 0.0f, 2.0f, 4.0f, 8.0f };
  const float thick2[] = { 2.0f, 3.0f };
  int dots = 0;

  for (int n = 0; n < shapeCount; n++)
  {
    for (float t : thick2)
    {
      for (float gap : near)
      {
        for (float o : { 1.0f, 3.0f })
        {
          for (float size : sizes)
          {
            for (float dos : dotOutlines)
            {
              beXhairStyle_t s = style(shapes[n][0], shapes[n][1], t, gap, 12.0f, o, 1, size, dos);
              beXhairGeom_t h = draw(s, 1.0f, CX, CY);
              beXhairGeom_t so = solid(s, 1.0f, CX, CY);
              Cover all;
              Cover solidAll;
              Cover frame;
              Cover dotFrame;
              Cover dot;
              Cover lines;

              all.add(h, OUTLINE);
              all.add(h, DOT_OUTLINE);
              all.add(h, LINES);
              all.add(h, DOT);
              solidAll.add(so, OUTLINE);
              solidAll.add(so, DOT_OUTLINE);
              solidAll.add(so, LINES);
              solidAll.add(so, DOT);
              frame.add(h, OUTLINE);
              dotFrame.add(h, DOT_OUTLINE);
              dot.add(h, DOT);
              lines.add(h, LINES);

              /* drawn together, the frame with everything on it covers what the solid outlines covered with it */
              checkSame(all, solidAll);
              /* nothing under the dot, nothing under the lines, the two frames not under each other */
              checkApart(frame, dot);
              checkApart(frame, dotFrame);
              checkApart(dotFrame, dot);
              checkApart(dotFrame, lines);
              checkApart(dotFrame, frame);
              checkApart(frame, lines);
              REQUIRE(frame.twice() == 0);
              REQUIRE(dotFrame.twice() == 0);
              REQUIRE(dot.pixels() > 0);
              dots++;
            }
          }
        }
      }
    }
  }
  REQUIRE(dots == shapeCount * 2 * 4 * 2 * 3 * 2);
}

TEST_CASE("Pixel crosshair: lines made transparent leave the frame of a cross", "[xhair]")
{
  /* lines 2 wide, 4 free from the center, 6 long, an outline 1 thick: the center on the boundary
     at 100; the top line in the columns 99 and 100, rows 90 to 95; its outline in the columns 98
     to 101, rows 89 to 96 */
  beXhairGeom_t g = draw(style(BE_XHAIR_CROSS, 0, 2.0f, 4.0f, 6.0f, 1.0f, 0, 0.0f, 0.0f), 1.0f, 100.0f, 100.0f);
  Cover frame;
  Cover lines;

  REQUIRE(g.count[LINES] == 4);
  /* four rectangles for the frame of a line: the strip on its left, on its right, and a cap at each end */
  REQUIRE(g.count[OUTLINE] == 16);
  frame.add(g, OUTLINE);
  lines.add(g, LINES);
  checkApart(frame, lines);
  /* across the top line, in the row 92: the frame on its left, the line itself with nothing under it, the frame on its right */
  REQUIRE(frame.at(98.5f, 92.5f) == 1);
  REQUIRE(lines.at(98.5f, 92.5f) == 0);
  REQUIRE(frame.at(99.5f, 92.5f) == 0);
  REQUIRE(lines.at(99.5f, 92.5f) == 1);
  REQUIRE(lines.at(100.5f, 92.5f) == 1);
  REQUIRE(frame.at(100.5f, 92.5f) == 0);
  REQUIRE(frame.at(101.5f, 92.5f) == 1);
  REQUIRE(lines.at(101.5f, 92.5f) == 0);
  REQUIRE(frame.at(97.5f, 92.5f) == 0);
  REQUIRE(frame.at(102.5f, 92.5f) == 0);
  /* the ends of the line: the frame closes them, beyond them nothing */
  REQUIRE(frame.at(99.5f, 89.5f) == 1);
  REQUIRE(lines.at(99.5f, 89.5f) == 0);
  REQUIRE(frame.at(99.5f, 88.5f) == 0);
  REQUIRE(frame.at(99.5f, 96.5f) == 1);
  REQUIRE(lines.at(99.5f, 96.5f) == 0);
  REQUIRE(frame.at(99.5f, 97.5f) == 0);      /* the gap before the center */
  /* the center itself stays free */
  REQUIRE(frame.at(99.5f, 99.5f) == 0);
  REQUIRE(frame.at(99.5f, 100.5f) == 0);
  REQUIRE(lines.at(99.5f, 99.5f) == 0);
}

TEST_CASE("Pixel crosshair: a dot made transparent leaves the frame of the dot, with the frame of the lines out of the dot", "[xhair]")
{
  /* lines 2 wide meeting at the center (no gap), 8 long, an outline 1 thick, a dot of 4 with an
     outline 1 thick: the dot in the square 98..101, its frame in 97..102 */
  beXhairGeom_t g = draw(style(BE_XHAIR_CROSS, 0, 2.0f, 0.0f, 8.0f, 1.0f, 1, 4.0f, 1.0f), 1.0f, 100.0f, 100.0f);
  Cover frame;
  Cover dotFrame;
  Cover dot;
  Cover lines;

  frame.add(g, OUTLINE);
  dotFrame.add(g, DOT_OUTLINE);
  dot.add(g, DOT);
  lines.add(g, LINES);
  REQUIRE(dot.pixels() == 16);
  /* nothing of the frame of the lines under the dot, and none of the frame of the dot */
  for (int y = 98; y < 102; y++)
  {
    for (int x = 98; x < 102; x++)
    {
      REQUIRE(frame.at(x + 0.5f, y + 0.5f) == 0);
      REQUIRE(dotFrame.at(x + 0.5f, y + 0.5f) == 0);
      REQUIRE(dot.at(x + 0.5f, y + 0.5f) == 1);
    }
  }
  /* the frame of the dot has its four corners left; the lines run in over the rest of it, their frame in front of them */
  REQUIRE(dotFrame.at(97.5f, 97.5f) == 1);
  REQUIRE(dotFrame.at(102.5f, 102.5f) == 1);
  REQUIRE(dotFrame.at(97.5f, 102.5f) == 1);
  REQUIRE(dotFrame.at(102.5f, 97.5f) == 1);
  REQUIRE(frame.at(98.5f, 97.5f) == 1);
  REQUIRE(lines.at(98.5f, 97.5f) == 0);
  REQUIRE(frame.at(99.5f, 97.5f) == 0);
  REQUIRE(lines.at(99.5f, 97.5f) == 1);
  checkApart(frame, dot);
  checkApart(frame, dotFrame);
  checkApart(dotFrame, lines);
  REQUIRE(frame.twice() == 0);
  REQUIRE(dotFrame.twice() == 0);
}

TEST_CASE("Pixel crosshair: the frame is the same after a mirror and after a turn where the shape is", "[xhair]")
{
  for (int n = 0; n < shapeCount; n++)
  {
    for (float t : thick)
    {
      beXhairStyle_t s = style(shapes[n][0], shapes[n][1], t, 3.0f, 12.0f, 2.0f, 1, 5.0f, 1.0f);
      beXhairGeom_t g = draw(s, 1.0f, CX, CY);
      Cover all;
      /* the center lies in the middle of a pixel for an X, a circle, a diamond and lines of odd thickness, on a boundary otherwise */
      int axis = (shapes[n][0] == BE_XHAIR_X || shapes[n][0] == BE_XHAIR_CIRCLE || shapes[n][1] != 0 || (int)t % 2 != 0) ? 200 : 199;

      all.add(g, OUTLINE);
      all.add(g, DOT_OUTLINE);
      all.add(g, LINES);
      all.add(g, DOT);
      INFO("shape " << shapes[n][0] << " turn " << shapes[n][1] << " thick " << t);
      checkMirror(all, axis);
      if (shapes[n][0] == BE_XHAIR_X || shapes[n][0] == BE_XHAIR_CIRCLE || shapes[n][1] != 0)
      {
        checkTurn(all);
      }
    }
  }
}

TEST_CASE("Pixel crosshair: the frames keep to a few hundred calls", "[xhair]")
{
  /* the settings the user played on 2026-12-16: lines 3 wide, a gap of 13, 25 long, an outline 4
     thick, a dot of 7. The frame takes more rectangles than the outline that lay under the lines
     had: inside the lines and outside them, each side of a row of its own. At 1920, and with
     r_ext_supersample (a unit of two render pixels) */
  REQUIRE(calls(draw(style(BE_XHAIR_X, 1, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 1.0f, 960.0f, 540.0f)) <= 330);
  REQUIRE(calls(draw(style(BE_XHAIR_X, 1, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 650);

  /* the circle: the frame inside the ring and outside it */
  REQUIRE(calls(draw(style(BE_XHAIR_CIRCLE, 0, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 1.0f, 960.0f, 540.0f)) <= 185);
  REQUIRE(calls(draw(style(BE_XHAIR_CIRCLE, 0, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 345);

  /* the circle turned: two runs in each of its rows and columns */
  REQUIRE(calls(draw(style(BE_XHAIR_CIRCLE, 1, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 1.0f, 960.0f, 540.0f)) <= 285);
  REQUIRE(calls(draw(style(BE_XHAIR_CIRCLE, 1, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 575);

  /* the diamond is the dearest shape: a row for every pixel of each of its four sides, the frame
     inside the lines and outside them in each; with an outline 1 thick less */
  REQUIRE(calls(draw(style(BE_XHAIR_SQUARE, 1, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 1.0f, 960.0f, 540.0f)) <= 310);
  REQUIRE(calls(draw(style(BE_XHAIR_SQUARE, 1, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 625);
  REQUIRE(calls(draw(style(BE_XHAIR_SQUARE, 1, 3.0f, 13.0f, 25.0f, 1.0f, 1, 7.0f, 1.0f), 1.0f, 960.0f, 540.0f)) <= 260);
  REQUIRE(calls(draw(style(BE_XHAIR_SQUARE, 1, 3.0f, 13.0f, 25.0f, 1.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 520);

  /* the cross and the square: four sides and their frames, whatever the size */
  REQUIRE(calls(draw(style(BE_XHAIR_CROSS, 0, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 40);
  REQUIRE(calls(draw(style(BE_XHAIR_SQUARE, 0, 3.0f, 13.0f, 25.0f, 4.0f, 1, 7.0f, 1.0f), 2.0f, 1920.0f, 1080.0f)) <= 60);
}

TEST_CASE("Pixel crosshair: at the largest size the frames are whole pixels that fit the lists", "[xhair]")
{
  /* the size slider goes up to 128, and with r_ext_supersample a unit is two render pixels. A
     frame that would not fit the list is drawn in bands of three, five ... pixels until it does:
     odd ones, so that the bands lie around their middles on the pixel grid */
  for (int n = 0; n < shapeCount; n++)
  {
    beXhairStyle_t s = style(shapes[n][0], shapes[n][1], 2.0f, 4.0f, 128.0f, 3.0f, 0, 0.0f, 0.0f);
    beXhairGeom_t g = draw(s, 2.0f, 960.0f, 540.0f);

    REQUIRE(g.count[LINES] > 0);
    REQUIRE(g.count[OUTLINE] > 0);
    if (shapes[n][0] == BE_XHAIR_X || shapes[n][0] == BE_XHAIR_CIRCLE || shapes[n][1] != 0)
    {
      for (int pass : { OUTLINE, LINES })
      {
        for (int i = 0; i < g.count[pass]; i++)
        {
          const float* r = g.rect[pass][i];

          REQUIRE(((int)r[2] % 2 == 1 || (int)r[3] % 2 == 1));
        }
      }
    }
    /* with a dot in the middle: whole pixels too, the frame cut around it, nothing lost */
    s.dot = 1;
    s.dotSize = 8.0f;
    s.dotOutline = 2.0f;
    g = draw(s, 2.0f, 960.0f, 540.0f);
    REQUIRE(g.count[DOT] == 1);
  }

  /* a ring too large for rows of one pixel: nothing is dropped, so it is still the same after a
     quarter turn around 540.5, 540.5 */
  beXhairGeom_t g = draw(style(BE_XHAIR_CIRCLE, 0, 20.0f, 60.0f, 400.0f, 20.0f, 0, 0.0f, 0.0f), 1.0f, 540.0f, 540.0f);
  int turned = 0;
  int total = 0;

  REQUIRE(g.count[LINES] > 0);
  REQUIRE(g.count[OUTLINE] > 0);
  for (int pass : { OUTLINE, LINES })
  {
    for (int i = 0; i < g.count[pass]; i++)
    {
      const float* r = g.rect[pass][i];

      turned += hasRect(g, pass, 1081.0f - r[1] - r[3], r[0], r[3], r[2]) ? 1 : 0;
    }
    total += g.count[pass];
  }
  REQUIRE(turned == total);
}
