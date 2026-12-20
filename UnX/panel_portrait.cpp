#include "panel_art.h"

#include <algorithm>
#include <cmath>

namespace unx { namespace panels {

namespace {

struct Vec3 { float x, y, z; };
struct Vec2 { float u, v; };
struct Vertex { Vec3 point; Vec2 uv; float light; };

struct Camera {
  float yaw, tilt, zoom = 1.f, x = .5f, y = .5f;
};

// Keep the head and identifying features legible at HUD size. In the rest
// pose some families have a very long tail, a raised weapon or spread wings.
Camera Framing (unsigned id)
{
  if (id <= 5 || id == 240) return { -.45f, .08f };
  if (id == 6)   return { -.4f, -.34f, 1.64f, .57f, .45f };
  if (id <= 8)   return { -.32f, .12f, 1.28f, .51f, .54f };
  if (id <= 15)  return { -.60f, .08f, 1.5f, .65f, .4f };
  if (id <= 21)  return { -.42f, .28f };
  if (id <= 27 || id == 239) return { -.72f, -.27f, 1.86f, .60f, .4f };
  if (id <= 30)  return { -.78f, .45f, 1.44f, .58f, .45f };
  if (id <= 34)  return { -1.12f, .24f, 1.14f };
  if (id <= 38 || id == 242) return { -.32f, -.46f, 1.36f, .54f, .5f };
  if (id <= 40)  return { -.44f, .28f, 1.5f };
  if (id <= 45)  return { -.56f, -.48f, 1.53f, .57f, .51f };
  if (id == 46)  return { -.31f, .18f, 1.34f, .6f, .56f };
  if (id == 50 || id == 220) return { -.54f, -.08f, 1.49f, .51f, .38f };
  if (id <= 54)  return { -.37f, .23f, 1.21f };
  if (id <= 57)  return { -.54f, .10f, 1.28f, .62f, .49f };
  if (id <= 63)  return { -.48f, .21f, 1.39f, .64f, .43f };
  if (id <= 65)  return { -.52f, .30f, 1.44f };
  if (id <= 67)  return { -.72f, .16f, 1.63f, .57f, .34f };
  if (id == 77 || id == 80) return { -.26f, .16f };
  if (id >= 78 && id <= 83) return { -.82f, -.44f, 1.25f };
  if (id == 84 || id == 217 || id == 244) return { -.77f, .24f, 1.43f, .63f, .52f };
  if (id == 85 || id == 86) return { -.61f, .20f, 2.4f, .51f, .19f };
  if (id == 87 || id == 88) return { -.56f, -.28f, 2.18f, .52f, .22f };
  if (id == 89 || id == 90) return { -.68f, -.35f, 2.31f, .61f, .46f };
  if (id == 95)  return { -.31f, .13f, 1.32f, .43f, .41f };
  if (id >= 181 && id <= 184) return { -.76f, .12f, 1.21f, .53f, .39f };
  if (id == 185 || id == 186) return { -.26f, .14f, 1.63f, .67f, .56f };
  if (id == 187) return { -.40f, .15f, 1.5f, .64f, .58f };
  if (id == 188) return { -.60f, -.3f, 1.58f, .54f, .39f };
  if (id == 189 || id == 190) return { -.94f, .25f, 1.7f, .48f, .75f };
  if (id == 207 || id == 208) return { -.23f, .16f, 1.44f, .5f, .35f };
  if (id == 210) return { 2.54f, .32f, 1.25f, .45f, .42f };
  if (id >= 214 && id <= 216) return { -.39f, .1f, 1.26f, .50f, .41f };
  if (id == 223 || id == 224) return { -.77f, .05f, 1.5f, .5f, .45f };
  return { -.46f, .12f };
}

struct Mesh {
  std::vector<Vertex> vertices;
  std::vector<unsigned> indices;

  bool read (const Bytes& data, const Camera& camera);
};

// Phyre stores one index buffer and a set of non-interleaved vertex streams
// per mesh segment. The two buffer lengths at the end of the cluster header
// let us validate every offset against its own buffer, including padding.
bool Mesh::read (const Bytes& data, const Camera& camera)
{
  if (data.size () < 84 || memcmp (data.data (), "RYHP", 4) ||
      memcmp (data.data () + 12, "11XD", 4))
    return false;

  const size_t indexBytes = data.get<uint32_t> (72);
  const size_t vertexBytes = data.get<uint32_t> (76);
  if (!indexBytes || indexBytes > 512 * 1024 || !vertexBytes ||
      vertexBytes > data.size () || indexBytes > data.size () - vertexBytes)
    return false;
  const size_t vertexBase = data.size () - vertexBytes;
  const size_t indexBase = vertexBase - indexBytes;

  const auto word = [&] (size_t pos) { return data.get<uint32_t> (pos); };
  size_t segment = 84;
  while (segment + 108 <= indexBase)
  {
    if (word (segment) == UINT32_MAX && word (segment + 88) == 0 &&
        word (segment + 48) < 65535 && word (segment + 52) &&
        word (segment + 52) <= indexBytes / 2 &&
        word (segment + 96) == word (segment + 52) * 2)
      break;
    ++segment;
  }

  const float s = std::sin (camera.yaw), c = std::cos (camera.yaw);
  const float t = std::sin (camera.tilt), h = std::cos (camera.tilt);
  const auto rotate = [=] (Vec3 v) -> Vec3 {
    const float z = v.z * c - v.x * s;
    return { v.x * c + v.z * s, v.y * h - z * t, z * h + v.y * t };
  };
  size_t stream = 84;
  for (size_t offset = 0; offset < indexBytes; segment += 108)
  {
    if (segment + 108 > indexBase || word (segment) != UINT32_MAX ||
        word (segment + 88) != offset || word (segment + 48) >= 65535)
      return false;
    const unsigned count = word (segment + 48) + 1;
    const unsigned length = word (segment + 52);
    if (!length || length % 3 || length > (indexBytes - offset) / 2 ||
        word (segment + 96) != length * 2)
      return false;

    // Position, normal and UV0 occupy the first three 64-byte stream
    // descriptors. Skip optional channels, skin weights and additional UVs.
    while (stream + 192 <= indexBase)
    {
      if (word (stream) == 12 && word (stream + 64) == 12 && word (stream + 128) == 8 &&
          word (stream + 4) == count && word (stream + 56) == count * 12 &&
          (offset || word (stream + 48) == 0))
        break;
      stream += offset ? 64 : 1;
    }
    if (stream + 192 > indexBase) return false;
    const size_t start = word (stream + 48);
    if (start > vertexBytes || count * 32 > vertexBytes - start ||
        word (stream + 112) != start + count * 12 || word (stream + 176) != start + count * 24)
      return false;
    stream += 5 * 64;

    const size_t pos = vertexBase + start;
    const unsigned base = unsigned (vertices.size ());
    for (unsigned i = 0; i < count; ++i)
    {
      const auto point = data.get<Vec3> (pos + i * 12);
      const auto normal = data.get<Vec3> (pos + count * 12 + i * 12);
      const auto uv = data.get<Vec2> (pos + count * 24 + i * 8);
      if (!(std::abs (point.x) < 1e5f && std::abs (point.y) < 1e5f && std::abs (point.z) < 1e5f &&
            std::abs (normal.x) <= 2 && std::abs (normal.y) <= 2 && std::abs (normal.z) <= 2 &&
            std::abs (uv.u) < 64 && std::abs (uv.v) < 64))
        return false;
      const auto n = rotate (normal);
      const float light = 1.f + .48f * (std::max) (0.f, -.35f * n.x - .6f * n.y - .68f * n.z);
      vertices.push_back ({ rotate (point), uv, light });
    }
    for (unsigned i = 0; i < length; ++i)
    {
      const unsigned index = data.get<uint16_t> (indexBase + offset + i * 2);
      if (index >= count) return false;
      indices.push_back (base + index);
    }
    offset = (offset + length * 2 + 3) & ~size_t (3);
  }
  return !vertices.empty ();
}

constexpr int Side = 176;

float Cross (const Vec3& a, const Vec3& b, float x, float y)
{
  return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
}

uint8_t Shade (uint8_t color, float light)
{
  return uint8_t ((std::min) (255.f, color * light));
}

void Triangle (Image& image, std::vector<float>& depth, const Image& tex,
               const Vertex& a, const Vertex& b, const Vertex& c)
{
  const auto& p = a.point;
  const auto& q = b.point;
  const auto& r = c.point;
  const float area = Cross (p, q, r.x, r.y);
  if (std::abs (area) < .001f) return;
  const int left = (std::max) (0, int ((std::min) ({ p.x, q.x, r.x })));
  const int top = (std::max) (0, int ((std::min) ({ p.y, q.y, r.y })));
  const int right = (std::min) (Side - 1, int ((std::max) ({ p.x, q.x, r.x })));
  const int bottom = (std::min) (Side - 1, int ((std::max) ({ p.y, q.y, r.y })));
  for (int y = top; y <= bottom; ++y)
    for (int x = left; x <= right; ++x)
    {
      const float u = Cross (q, r, x + .5f, y + .5f) / area;
      const float v = Cross (r, p, x + .5f, y + .5f) / area;
      const float w = 1.f - u - v;
      if (u < 0 || v < 0 || w < 0) continue;
      const float distance = u * p.z + v * q.z + w * r.z;
      float& nearest = depth [y * Side + x];
      if (distance >= nearest) continue;
      const float s = a.uv.u * u + b.uv.u * v + c.uv.u * w;
      const float t = a.uv.v * u + b.uv.v * v + c.uv.v * w;
      const auto color = tex.at (int ((s - std::floor (s)) * tex.width) % tex.width,
                                 int ((t - std::floor (t)) * tex.height) % tex.height);
      if (color.a < 48) continue;
      const float light = u * a.light + v * b.light + w * c.light;
      image.at (x, y) = { Shade (color.r, light), Shade (color.g, light),
                          Shade (color.b, light), 255 };
      nearest = distance;
    }
}

} // namespace

Image Portrait (const Archive& archive, uint16_t model)
{
  if (!model || model > 511) return {};
  char name [8];
  sprintf_s (name, "m%03u", unsigned (model));
  const std::string root = std::string ("ffx_data/gamedata/ps3data/chr/mon/") + name;
  Mesh mesh;
  const Camera camera = Framing (model);
  if (!mesh.read (archive.read (root + "/mdl/d3d11/" + name + ".dae.phyre"), camera))
    return {};
  const Image tex = Image::texture (archive.read (root + "/tex/d3d11/" + name + ".dds.phyre"));
  if (tex.empty ()) return {};

  float left = 1e6f, right = -1e6f, top = 1e6f, bottom = -1e6f;
  for (const auto& v : mesh.vertices)
  {
    left = (std::min) (v.point.x, left);
    right = (std::max) (v.point.x, right);
    top = (std::min) (v.point.y, top);
    bottom = (std::max) (v.point.y, bottom);
  }
  const float extent = (std::max) (right - left, bottom - top);
  if (extent < .001f) return {};
  const float scale = (Side - 6.f) * camera.zoom / extent;
  for (auto& v : mesh.vertices)
  {
    v.point.x = (v.point.x - (left + (right - left) * camera.x)) * scale + Side * .5f;
    v.point.y = (v.point.y - (top + (bottom - top) * camera.y)) * scale + Side * .5f;
  }
  Image picture (Side, Side);
  std::vector<float> depth (Side * Side, 1e6f);
  for (size_t i = 0; i < mesh.indices.size (); i += 3)
    Triangle (picture, depth, tex, mesh.vertices [mesh.indices [i]],
              mesh.vertices [mesh.indices [i + 1]], mesh.vertices [mesh.indices [i + 2]]);
  // Resolve the four coverage samples before caching. All 102 portraits
  // together then take about 3 MiB in the game's 32-bit address space.
  Image icon (Side / 2, Side / 2);
  for (int y = 0; y < icon.height; ++y)
    for (int x = 0; x < icon.width; ++x)
    {
      unsigned r = 0, g = 0, b = 0, n = 0;
      for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i)
        {
          const auto& pixel = picture.at (2 * x + i, 2 * y + j);
          if (!pixel.a) continue;
          r += pixel.r;
          g += pixel.g;
          b += pixel.b;
          ++n;
        }
      if (n) icon.at (x, y) = { uint8_t (r / n), uint8_t (g / n), uint8_t (b / n), uint8_t (255 * n / 4) };
    }
  return icon;
}

} }
