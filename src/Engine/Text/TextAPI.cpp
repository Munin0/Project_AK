// | -------------------------------
#include "TextAPI.hpp"
// | -------------------------------
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Text/LineWrap.hpp"
#include "Engine/Text/Utf8.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "glm/ext/vector_float2.hpp"
// | -------------------------------
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
// | -------------------------------

namespace ENG
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  TextAPI* TextAPI::m_textAPI = nullptr;

  TextAPI& TextAPI::Get(void)
  {
    if(!m_textAPI)
      m_textAPI = new TextAPI();
    return *m_textAPI;
  }

  void TextAPI::Destroy(void)
  {
    delete m_textAPI;
  }

  std::string TextAPI::FormatText(const char* format, ...)
  {
    va_list args;

    va_start(args, format);
    int size = std::vsnprintf(nullptr, 0, format, args);
    va_end(args);

    if (size <= 0)
        return {};
    std::string result(size, '\0');

    va_start(args, format);
    std::vsnprintf(result.data(), size + 1, format, args);
    va_end(args);

    return result;
  }

  void TextAPI::DrawText(const Font& font, float x, float y, float size, const std::string& text)
  {
    auto& b = Render::Get().GetBatcher();
    const auto tx = font.GetTexture();
    const Vector2 pos = {x,y};
    float scaleFactor = size / font.GetLineHeight();

    glm::vec2 cursor = pos;
    
    for(unsigned char c : text)
    {
      if(c == '\n')
      {
        cursor.x = pos.x;
        cursor.y -= font.GetLineHeight();
        continue;
      }
        
      const Glyph* g = font.GetGlyphs((int)c);
      if(!g) continue;
      
      glm::vec2 quadPos  = cursor + glm::vec2(g->xoff, g->yoff) * scaleFactor;
      glm::vec2 quadSize = glm::vec2(g->xoff2 - g->xoff, g->yoff2 - g->yoff) * scaleFactor;

      b.DrawGlyph(quadPos, quadSize, tx, {g->u0, g->v0}, {g->u1, g->v1}, Color::White);

      cursor.x += g->xadvance * scaleFactor;
    }
  }

  void TextAPI::DrawTextEx(const Font& font, const Vector2& position, const std::string& text, float size, const Color& color,
                           const std::vector<float>& lineOffsets)
  {
    auto& b = Render::Get().GetBatcher();
    const auto tx = font.GetTexture();
    float scaleFactor = size / font.GetLineHeight();

    size_t line = 0;
    auto lineX = [&]() { return position.x + (line < lineOffsets.size() ? lineOffsets[line] : 0.0f); };
    glm::vec2 cursor = {lineX(), position.y};
    
    // UTF-8: one glyph per codepoint ("ó" is two bytes but one glyph).
    for(size_t i = 0; i < text.size();)
    {
      const uint32_t c = Utf8::Next(text, i);
      if(c == '\n')
      {
        ++line;
        cursor.x = lineX();
        cursor.y += font.GetLineHeight() * scaleFactor;
        continue;
      }

      const Glyph* g = font.GetGlyphs(static_cast<int>(c));
      if(!g) continue;
      
      glm::vec2 quadPos  = cursor + glm::vec2(g->xoff, g->yoff) * scaleFactor;
      glm::vec2 quadSize = glm::vec2(g->xoff2 - g->xoff, g->yoff2 - g->yoff) * scaleFactor;

      b.DrawGlyph(quadPos, quadSize, tx, {g->u0, g->v0}, {g->u1, g->v1}, color);

      cursor.x += g->xadvance * scaleFactor;
    }
  }

  float TextAPI::GetMeasureText(const Font* font, const std::string& text, const float fontSize)
  {
    // Same width as GetMeasureTextEx().x
    return GetMeasureTextEx(font, text, fontSize).x;
  }

  // X = width of the widest line, Y = line height (fontSize, or the font's own if 0) * lines.
  Vector2 TextAPI::GetMeasureTextEx(const Font* font, const std::string& text, const float fontSize)
  {
    float scale = fontSize != 0 ? fontSize / font->GetLineHeight() : 1.0f;
    float measure = 0.0f;   // current line
    float widest  = 0.0f;
    // UTF-8 codepoints; glyphs missing in the font are skipped (as DrawTextEx does).
    for(size_t i = 0; i < text.size();)
    {
      const uint32_t c = Utf8::Next(text, i);
      if(c == '\n')
      {
        widest  = std::max(widest, measure);
        measure = 0.0f;
        continue;
      }
      if(const Glyph* g = font->GetGlyphs(static_cast<int>(c)))
        measure += g->xadvance * scale;
    }
    float height = fontSize != 0 ? fontSize : font->GetLineHeight();
    return {std::max(widest, measure), height * static_cast<float>(CountLines(text))};
  }

  int TextAPI::CountLines(const std::string& text)
  {
    return 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  }

  std::vector<TextLine> TextAPI::WrapLines(const Font* font, const std::string& text, float fontSize, float maxWidth)
  {
    if(!font)
      return {};
    // Same widths as GetMeasureTextEx(): a glyph missing in the font takes no space.
    const float scale = fontSize != 0 ? fontSize / font->GetLineHeight() : 1.0f;
    return WrapText(text, maxWidth, [&](uint32_t c)
    {
      const Glyph* g = font->GetGlyphs(static_cast<int>(c));
      return g ? g->xadvance * scale : 0.0f;
    });
  }

  std::vector<float> TextAPI::GetLineOffsets(const Font* font, const std::string& text, float fontSize, float factor)
  {
    std::vector<float> offsets;
    if(!font || factor == 0.0f || text.find('\n') == std::string::npos)
      return offsets;

    const float width = GetMeasureTextEx(font, text, fontSize).x;
    for(size_t start = 0; start <= text.size();)
    {
      const size_t end = std::min(text.find('\n', start), text.size());
      offsets.push_back((width - GetMeasureTextEx(font, text.substr(start, end - start), fontSize).x) * factor);
      start = end + 1;
    }
    return offsets;
  }

  float TextAPI::GetCenteredBaseline(float centerY, const std::string& text, float height)
  {
    // One line: a quarter of its height below the center. The others grow the block
    // downwards, so the first one goes up half of what they add.
    const float line = height / static_cast<float>(CountLines(text));
    return centerY + line / 4.0f - (height - line) / 2.0f;
  }

}
