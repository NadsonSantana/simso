#ifndef CANVAS_H
#define CANVAS_H

#include <cstdint>
#include <set>
#include <string>
#include <vector>

struct color {
  uint8_t r, g, b;
};

enum class text_anchor { START, MIDDLE, END };

// superfície de desenho: o mesmo desenho do Gantt vira SVG ou PNG.
// Coordenadas em pixels lógicos; y do texto é o centro vertical da linha.
class Canvas {
public:
  virtual ~Canvas() = default;
  virtual void rect(double x, double y, double w, double h, color fill) = 0;
  virtual void outline(double x, double y, double w, double h, color stroke) = 0;
  virtual void hatch(double x, double y, double w, double h, color bg, color fg) = 0;
  virtual void line(double x1, double y1, double x2, double y2, color c, double width, bool dashed) = 0;
  // triângulo de altura size com a base em y (pointing_down) ou o vértice em y
  virtual void triangle(double cx, double y, double size, color c, bool pointing_down) = 0;
  virtual void text(double x, double y, const std::string &s, color c, double size, text_anchor anchor,
                    bool bold) = 0;
  virtual double text_width(const std::string &s, double size) const = 0;
};

class SvgCanvas : public Canvas {
public:
  SvgCanvas(double width, double height, color background);

  void rect(double x, double y, double w, double h, color fill) override;
  void outline(double x, double y, double w, double h, color stroke) override;
  void hatch(double x, double y, double w, double h, color bg, color fg) override;
  void line(double x1, double y1, double x2, double y2, color c, double width, bool dashed) override;
  void triangle(double cx, double y, double size, color c, bool pointing_down) override;
  void text(double x, double y, const std::string &s, color c, double size, text_anchor anchor, bool bold) override;
  double text_width(const std::string &s, double size) const override;

  std::string str() const; // documento SVG completo

private:
  double width, height;
  std::string defs, body;
  std::set<std::string> patterns;
};

// rasteriza em memória e grava PNG (stb_image_write); texto com stb_easy_font
class RasterCanvas : public Canvas {
public:
  RasterCanvas(double width, double height, color background, int scale = 2);

  void rect(double x, double y, double w, double h, color fill) override;
  void outline(double x, double y, double w, double h, color stroke) override;
  void hatch(double x, double y, double w, double h, color bg, color fg) override;
  void line(double x1, double y1, double x2, double y2, color c, double width, bool dashed) override;
  void triangle(double cx, double y, double size, color c, bool pointing_down) override;
  void text(double x, double y, const std::string &s, color c, double size, text_anchor anchor, bool bold) override;
  double text_width(const std::string &s, double size) const override;

  bool write_png(const std::string &path) const;

private:
  void fill_px(int x0, int y0, int x1, int y1, color c);

  int w, h, scale;
  std::vector<uint8_t> pixels;
};

#endif
