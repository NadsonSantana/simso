#include "canvas.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
#include "stb_easy_font.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// ---------------------------------------------------------------- SVG

static std::string hex(color c) {
  char buf[8];
  std::snprintf(buf, sizeof(buf), "#%02x%02x%02x", c.r, c.g, c.b);
  return buf;
}

static std::string num(double v) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.1f", v);
  return buf;
}

static std::string escape_xml(const std::string &s) {
  std::string out;
  for (char c : s) {
    switch (c) {
    case '&':
      out += "&amp;";
      break;
    case '<':
      out += "&lt;";
      break;
    case '>':
      out += "&gt;";
      break;
    case '"':
      out += "&quot;";
      break;
    default:
      out += c;
    }
  }
  return out;
}

static size_t codepoints(const std::string &s) {
  size_t n = 0;
  for (unsigned char c : s) {
    if ((c & 0xC0) != 0x80) {
      n++;
    }
  }
  return n;
}

SvgCanvas::SvgCanvas(double width, double height, color background) : width(width), height(height) {
  rect(0, 0, width, height, background);
}

void SvgCanvas::rect(double x, double y, double w, double h, color fill) {
  body += "<rect x=\"" + num(x) + "\" y=\"" + num(y) + "\" width=\"" + num(w) + "\" height=\"" + num(h) +
          "\" fill=\"" + hex(fill) + "\"/>\n";
}

void SvgCanvas::outline(double x, double y, double w, double h, color stroke) {
  body += "<rect x=\"" + num(x + 0.5) + "\" y=\"" + num(y + 0.5) + "\" width=\"" + num(w - 1) + "\" height=\"" +
          num(h - 1) + "\" fill=\"none\" stroke=\"" + hex(stroke) + "\"/>\n";
}

void SvgCanvas::hatch(double x, double y, double w, double h, color bg, color fg) {
  std::string id = "h" + hex(bg).substr(1) + hex(fg).substr(1);
  if (patterns.insert(id).second) {
    defs += "<pattern id=\"" + id +
            "\" width=\"6\" height=\"6\" patternUnits=\"userSpaceOnUse\" patternTransform=\"rotate(45)\">"
            "<rect width=\"6\" height=\"6\" fill=\"" +
            hex(bg) + "\"/><line x1=\"0\" y1=\"0\" x2=\"0\" y2=\"6\" stroke=\"" + hex(fg) +
            "\" stroke-width=\"3\"/></pattern>\n";
  }
  body += "<rect x=\"" + num(x) + "\" y=\"" + num(y) + "\" width=\"" + num(w) + "\" height=\"" + num(h) +
          "\" fill=\"url(#" + id + ")\"/>\n";
}

void SvgCanvas::line(double x1, double y1, double x2, double y2, color c, double width, bool dashed) {
  body += "<line x1=\"" + num(x1) + "\" y1=\"" + num(y1) + "\" x2=\"" + num(x2) + "\" y2=\"" + num(y2) +
          "\" stroke=\"" + hex(c) + "\" stroke-width=\"" + num(width) + "\"" +
          (dashed ? " stroke-dasharray=\"4 3\"" : "") + "/>\n";
}

void SvgCanvas::triangle(double cx, double y, double size, color c, bool pointing_down) {
  double half = size * 0.6;
  std::string pts = pointing_down
                        ? num(cx - half) + "," + num(y) + " " + num(cx + half) + "," + num(y) + " " + num(cx) + "," +
                              num(y + size)
                        : num(cx) + "," + num(y) + " " + num(cx + half) + "," + num(y + size) + " " + num(cx - half) +
                              "," + num(y + size);
  body += "<polygon points=\"" + pts + "\" fill=\"" + hex(c) + "\"/>\n";
}

void SvgCanvas::text(double x, double y, const std::string &s, color c, double size, text_anchor anchor, bool bold) {
  const char *a = anchor == text_anchor::START ? "start" : anchor == text_anchor::MIDDLE ? "middle" : "end";
  body += "<text x=\"" + num(x) + "\" y=\"" + num(y) + "\" font-size=\"" + num(size) + "\" fill=\"" + hex(c) +
          "\" text-anchor=\"" + a + "\" dominant-baseline=\"central\"" + (bold ? " font-weight=\"bold\"" : "") +
          ">" + escape_xml(s) + "</text>\n";
}

double SvgCanvas::text_width(const std::string &s, double size) const {
  return codepoints(s) * size * 0.6; // fonte monoespaçada
}

std::string SvgCanvas::str() const {
  return "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + num(width) + "\" height=\"" + num(height) +
         "\" viewBox=\"0 0 " + num(width) + " " + num(height) +
         "\" font-family=\"DejaVu Sans Mono, Menlo, Consolas, monospace\">\n<defs>\n" + defs + "</defs>\n" + body +
         "</svg>\n";
}

// ---------------------------------------------------------------- PNG

// A fonte bitmap só tem ASCII. Letras acentuadas viram a letra base e o acento
// é desenhado à parte (ver draw_accent), para "execução" sair com til e cedilha.
enum class accent : char { NONE = '0', GRAVE = 'g', ACUTE = 'a', CIRCUMFLEX = 'c', TILDE = 't', DIAERESIS = 'd', CEDILLA = 'C' };

struct ascii_text {
  std::string chars;           // letras base
  std::vector<accent> accents; // um por letra
};

static ascii_text to_ascii(const std::string &s) {
  // U+00C0..U+00FF: letra base e acento
  static const char *latin1 = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
  static const char *marks = "gactd00Cgacdgacd0tgactd00gacda00";
  ascii_text out;
  auto push = [&](char c, accent a) {
    out.chars += c;
    out.accents.push_back(a);
  };
  for (size_t i = 0; i < s.size(); i++) {
    unsigned char c = s[i];
    if (c < 0x80) {
      push(static_cast<char>(c), accent::NONE);
    } else if (c == 0xC3 && i + 1 < s.size()) {
      unsigned char d = s[++i];
      int idx = d - 0x80;
      if (idx >= 0 && idx < 64) {
        push(latin1[idx], static_cast<accent>(marks[idx % 32]));
      } else {
        push('?', accent::NONE);
      }
    } else if (c == 0xC2 && i + 1 < s.size()) {
      unsigned char d = s[++i];
      push(d == 0xB7 ? '-' : ' ', accent::NONE); // "·"
    } else {
      while (i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
        i++;
      }
      push('?', accent::NONE);
    }
  }
  return out;
}

// a stb_easy_font desenha letras com ~7 px de altura; size é a altura do texto em px
static double font_scale(double size) { return size / 9.0; }

RasterCanvas::RasterCanvas(double width, double height, color background, int scale)
    : w(static_cast<int>(std::ceil(width * scale))), h(static_cast<int>(std::ceil(height * scale))), scale(scale),
      pixels(static_cast<size_t>(w) * h * 3) {
  fill_px(0, 0, w, h, background);
}

void RasterCanvas::fill_px(int x0, int y0, int x1, int y1, color c) {
  x0 = std::max(0, x0);
  y0 = std::max(0, y0);
  x1 = std::min(w, x1);
  y1 = std::min(h, y1);
  for (int y = y0; y < y1; y++) {
    uint8_t *p = &pixels[(static_cast<size_t>(y) * w + x0) * 3];
    for (int x = x0; x < x1; x++) {
      *p++ = c.r;
      *p++ = c.g;
      *p++ = c.b;
    }
  }
}

void RasterCanvas::rect(double x, double y, double rw, double rh, color fill) {
  fill_px(static_cast<int>(std::lround(x * scale)), static_cast<int>(std::lround(y * scale)),
          static_cast<int>(std::lround((x + rw) * scale)), static_cast<int>(std::lround((y + rh) * scale)), fill);
}

void RasterCanvas::outline(double x, double y, double rw, double rh, color stroke) {
  double t = 1.0;
  rect(x, y, rw, t, stroke);
  rect(x, y + rh - t, rw, t, stroke);
  rect(x, y, t, rh, stroke);
  rect(x + rw - t, y, t, rh, stroke);
}

void RasterCanvas::hatch(double x, double y, double rw, double rh, color bg, color fg) {
  int x0 = std::max(0, static_cast<int>(std::lround(x * scale)));
  int y0 = std::max(0, static_cast<int>(std::lround(y * scale)));
  int x1 = std::min(w, static_cast<int>(std::lround((x + rw) * scale)));
  int y1 = std::min(h, static_cast<int>(std::lround((y + rh) * scale)));
  int period = 6 * scale;
  for (int py = y0; py < y1; py++) {
    for (int px = x0; px < x1; px++) {
      color c = ((px + py) % period) < 3 * scale / 2 ? fg : bg;
      uint8_t *p = &pixels[(static_cast<size_t>(py) * w + px) * 3];
      p[0] = c.r;
      p[1] = c.g;
      p[2] = c.b;
    }
  }
}

void RasterCanvas::line(double x1, double y1, double x2, double y2, color c, double width, bool dashed) {
  double dx = x2 - x1, dy = y2 - y1;
  double length = std::sqrt(dx * dx + dy * dy);
  int steps = std::max(1, static_cast<int>(std::ceil(length * scale)));
  int t = std::max(1, static_cast<int>(std::lround(width * scale)));
  for (int i = 0; i <= steps; i++) {
    double f = static_cast<double>(i) / steps;
    if (dashed && static_cast<int>(f * length) % 7 >= 4) {
      continue; // traço de 4 px, espaço de 3 px
    }
    int px = static_cast<int>(std::lround((x1 + dx * f) * scale)) - t / 2;
    int py = static_cast<int>(std::lround((y1 + dy * f) * scale)) - t / 2;
    fill_px(px, py, px + t, py + t, c);
  }
}

void RasterCanvas::triangle(double cx, double y, double size, color c, bool pointing_down) {
  int rows = std::max(1, static_cast<int>(std::lround(size * scale)));
  double half = size * 0.6 * scale;
  int top = static_cast<int>(std::lround(y * scale));
  int center = static_cast<int>(std::lround(cx * scale));
  for (int i = 0; i < rows; i++) {
    double f = static_cast<double>(i) / rows;
    double span = pointing_down ? half * (1 - f) : half * f;
    int hw = static_cast<int>(std::lround(span));
    fill_px(center - hw, top + i, center + hw + 1, top + i + 1, c);
  }
}

double RasterCanvas::text_width(const std::string &s, double size) const {
  std::string a = to_ascii(s).chars;
  return stb_easy_font_width(a.data()) * font_scale(size);
}

// Acento sobre (ou cedilha sob) a letra que começa em gx, em unidades da fonte:
// minúsculas ocupam as linhas 2..7 e maiúsculas 0..7, com a letra entre x e x+4.
static void draw_accent(RasterCanvas &cv, double ox, double oy, double k, double gx, char base, accent a, color c) {
  bool narrow = base == 'i' || base == 'I';
  double x0 = narrow ? gx - 1.5 : gx; // "i" tem 1 unidade: o acento centraliza sobre ela
  double top = std::isupper(static_cast<unsigned char>(base)) ? -2.0 : (base == 'i' ? -1.0 : 0.0);
  auto px = [&](double ux, double uy, double uw = 1, double uh = 1) { cv.rect(ox + ux * k, oy + uy * k, uw * k, uh * k, c); };
  switch (a) {
    case accent::ACUTE:
      px(x0 + 2, top);
      px(x0 + 1, top + 1);
      break;
    case accent::GRAVE:
      px(x0 + 1, top);
      px(x0 + 2, top + 1);
      break;
    case accent::CIRCUMFLEX:
      px(x0 + 0.5, top + 1);
      px(x0 + 1.5, top);
      px(x0 + 2.5, top + 1);
      break;
    case accent::TILDE:
      px(x0, top + 1);
      px(x0 + 1, top);
      px(x0 + 2, top + 1);
      px(x0 + 3, top);
      break;
    case accent::DIAERESIS:
      px(x0 + 0.5, top + 1);
      px(x0 + 2.5, top + 1);
      break;
    case accent::CEDILLA:
      px(x0 + 2, 7);
      px(x0 + 1, 8, 2, 1);
      break;
    case accent::NONE:
      break;
  }
}

void RasterCanvas::text(double x, double y, const std::string &s, color c, double size, text_anchor anchor,
                        bool bold) {
  ascii_text t = to_ascii(s);
  std::string a = t.chars;
  if (a.empty()) {
    return;
  }

  // cada vértice: x, y, z (float) + cor (4 bytes) = 4 floats; 4 vértices por quad
  std::vector<float> buffer(a.size() * 80 + 64);
  unsigned char rgba[4] = {c.r, c.g, c.b, 255};
  int quads = stb_easy_font_print(0, 0, a.data(), rgba, buffer.data(), static_cast<int>(buffer.size() * sizeof(float)));

  double k = font_scale(size);
  double width = stb_easy_font_width(a.data()) * k;
  double ox = anchor == text_anchor::START ? x : anchor == text_anchor::MIDDLE ? x - width / 2 : x - width;
  double oy = y - 3.5 * k;

  for (int q = 0; q < quads; q++) {
    const float *v0 = &buffer[q * 16];     // vértice 0: canto superior esquerdo
    const float *v2 = &buffer[q * 16 + 8]; // vértice 2: canto inferior direito
    double qx = ox + v0[0] * k, qy = oy + v0[1] * k;
    double qw = (v2[0] - v0[0]) * k, qh = (v2[1] - v0[1]) * k;
    rect(qx, qy, qw, qh, c);
    if (bold) {
      rect(qx + 0.5, qy, qw, qh, c);
    }
  }

  // posição de cada letra = soma dos avanços das anteriores
  double gx = 0;
  for (size_t i = 0; i < a.size(); i++) {
    if (t.accents[i] != accent::NONE) {
      draw_accent(*this, ox, oy, k, gx, a[i], t.accents[i], c);
      if (bold) {
        draw_accent(*this, ox + 0.5, oy, k, gx, a[i], t.accents[i], c);
      }
    }
    char one[2] = {a[i], '\0'};
    gx += stb_easy_font_width(one);
  }
}

bool RasterCanvas::write_png(const std::string &path) const {
  return stbi_write_png(path.c_str(), w, h, 3, pixels.data(), w * 3) != 0;
}
