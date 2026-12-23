#include <cstdarg>
#include <cstring>

#include <simpleUI.h>
#include <SUIshader.h>
#include <utf8proc.h>

#include <freetype2/ft2build.h>
#include FT_FREETYPE_H
#include <harfbuzz/hb.h>
#include <harfbuzz/hb-ft.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_RECT_PACK_IMPLEMENTATION

#include <sstream>

using enum SIMPLEUI_CORE::KeyboardKey;
using SIMPLEUI_CORE::IsKeyPressed;
using SIMPLEUI_CORE::IsKeyDown;
using SIMPLEUI_CORE::IsKeyRepeated;

namespace {
	#ifdef GLES30
		constexpr int MAX_TEXTURE_LIMIT = 4096;
	#else
		constexpr int MAX_TEXTURE_LIMIT = 16384;
	#endif
}

#include <stb_image_write.h>
#include <stb_rect_pack.h>

#if defined(_WIN32)
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#define WIN32_LEAN_AND_MEAN
	#define NOGDI
	#define NOUSER
	#include <windows.h>
#endif

void SIMPLEUI_CONTEXT::PushClip(const SIMPLEUI_CONTEXT::ClipData& c) {
    if (clips.size() >= MAX_CLIP_STACK_SIZE) {
        clipStack.push_back(clipStack.empty() ? -1 : clipStack.back());
        return;
    }

    float a = c.rotation * DEG2RAD;
    float ca = cosf(a), sa = sinf(a);

    float lx = c.w * 0.5f - c.origin.x;
    float ly = c.h * 0.5f - c.origin.y;

    ClipDesc d;
    d.cx = c.x + c.origin.x + lx * ca - ly * sa;
    d.cy = c.y + c.origin.y + lx * sa + ly * ca;
    d.hw = c.w * 0.5f;
    d.hh = c.h * 0.5f;
    d.cosA = ca;
    d.sinA = sa;
    d.radius = c.roundness * std::min(c.w, c.h) * 0.5f;
    d.parent = clipStack.empty() ? -1.0f : (float)clipStack.back();

    clips.push_back(d);
    clipStack.push_back((int)clips.size() - 1);
}

void SIMPLEUI_CONTEXT::PopClip() {
    clipStack.pop_back();
}

void SIMPLEUI_CONTEXT::UpdateSignals() {
    for (auto sig : SIMPLEUI_CONTEXT::ActiveSignals) {
        sig->Update();
    }

    for (auto& [link, signals] : SIMPLEUI_CONTEXT::SafeActiveSignals) {
        for (auto sig : signals) {
            sig->Update();
        }
    }
}

void SIMPLEUI_CONTEXT::SetWindowSize(int newW, int newH) {
    GetCurrentContext()->changeWindowSize = SIMPLEUI_CORE::Vector2{ (float)newW, (float)newH };
    GetCurrentContext()->changeWindowSizeB = true;
}

void SIMPLEUI_CONTEXT::SetWindowPosition(int newX, int newY) {
    SIMPLEUI_CORE::SetWindowPosition(newX, newY);
}

SIMPLEUI_CORE::Vector2 SIMPLEUI_CONTEXT::GetWindowSize() {
    return {GetCurrentContext()->winWidth, GetCurrentContext()->winHeight};
}

SIMPLEUI_CORE::Vector2 SIMPLEUI_CONTEXT::GetWindowPosition() {
    return SIMPLEUI_CORE::GetWindowPosition();
}

void SIMPLEUI_CONTEXT::SetWindowIcon(const std::string& name) {
	if (SIMPLEUI_CORE::IsWindowReady()) {
		auto it1 = GetCurrentContext()->loadedImages.find(name);
		if (it1 != GetCurrentContext()->loadedImages.end()) {
			SIMPLEUI_CORE::SetWindowIcon(it1->second.first);
		}
	}
}

void SIMPLEUI_CONTEXT::SetWindowIcon(const SIMPLEUI_CORE::Image& icon) {
	if (SIMPLEUI_CORE::IsWindowReady()) {
		SIMPLEUI_CORE::SetWindowIcon(icon);
	}
}

void SIMPLEUI_CONTEXT::SetMinimalWindowSize(int newX, int newY) {
    GetCurrentContext()->windowMinimalSize = SIMPLEUI_CORE::Vector2{ (float)newX, (float)newY };
}

void SIMPLEUI_CONTEXT::ChangeWindowColor(SIMPLEUI_CORE::Color c) {
    GetCurrentContext()->windowColor = c;
}

void SIMPLEUI_CONTEXT::SetWindowRenderCondition(WaitEventCondition c) {
    GetCurrentContext()->rcondition = c;
}

namespace SIMPLEUI_GRAPHICS_WRAPS {
	void BeginShaderMode(SIMPLEUI_CORE::Shader shader) {
		GetCurrentContext()->currentCustomShader = shader.id;
		FlushRectanglesBatch();
		SIMPLEUI_CORE::BeginShaderMode(shader);
	}

	void EndShaderMode() {
		FlushRectanglesBatch();
		GetCurrentContext()->currentCustomShader = -1;
		SIMPLEUI_CORE::EndShaderMode();
	}

	void BeginTextureMode(SIMPLEUI_CORE::RenderTexture texture) {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::BeginTextureMode(texture);
	}

	void EndTextureMode() {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::EndTextureMode();
	}

	void BeginBlendMode(SIMPLEUI_CORE::BlendMode mode) {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::BeginBlendMode(mode);
	}

	void EndBlendMode() {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::EndBlendMode();
	}

	void StopClipping() {
		GetCurrentContext()->clipping = false;
	}

	void ResumeClipping() {
		GetCurrentContext()->clipping = true;
	}

	void DrawLineEx(SIMPLEUI_CORE::Vector2 s, SIMPLEUI_CORE::Vector2 e, 
		float t, SIMPLEUI_CORE::Color c, SIMPLEUI_CORE::Vector2 Pos,
		SIMPLEUI_CORE::Vector2 Origin, float Rotation, float Roundness) {
		float rad = Rotation * DEG2RAD;
		float cs = cosf(rad);
		float sn = sinf(rad);
		float ox = Pos.x + Origin.x;
		float oy = Pos.y + Origin.y;

		auto rot = [&](SIMPLEUI_CORE::Vector2 p) {
			float dx = p.x - ox;
			float dy = p.y - oy;
			return SIMPLEUI_CORE::Vector2{ ox + dx * cs - dy * sn, oy + dx * sn + dy * cs };
		};

		SIMPLEUI_CORE::Vector2 a = rot(s);
		SIMPLEUI_CORE::Vector2 b = rot(e);

		float dx = b.x - a.x;
		float dy = b.y - a.y;
		float len = sqrtf(dx * dx + dy * dy);
		if (len <= 0.0f or t <= 0.0f or !c.a) return;

		RoundRectData rec = {
			{ a.x, a.y - t * 0.5f }, { len, t },
			c, c,
			0.0f, Roundness, 0.0f,
			0,
			atan2f(dy, dx) * RAD2DEG,
			{ 0.0f, t * 0.5f }
		};

		DrawRoundRectBatch(rec);
	}

	void DrawTexturePro(SIMPLEUI_CORE::Texture texture, 
		SIMPLEUI_CORE::Vector2 position, SIMPLEUI_CORE::Vector2 size, 
		SIMPLEUI_CORE::Rectangle source, SIMPLEUI_CORE::Rectangle destination, 
		SIMPLEUI_CORE::Vector2 origin, float rotation, SIMPLEUI_CORE::Color color, 
		float roundness, int ImgGradI, int ImgGradR) {
		RoundRectData rec = {
			position,
			size,
			color, {255,255,255,255},
			0.0f, roundness, 1.0f,
			0,
			rotation,
			origin,
			texture,
			source,
			destination
		};

		rec.GradientIndex = ImgGradI;
		rec.GradientRotation = ImgGradR;

		DrawRoundRectBatch(rec);
	}
}


//!////////////////////////////////////////////////////////////
//!                      ATLASES PART                        //
//!////////////////////////////////////////////////////////////

struct Atlas::AtlasImpl {
    std::vector<stbrp_node> nodes;
	stbrp_context ctx;
};

void Atlas::queryDelete() {
    secondsBeforeDeleting = 3;
    GetCurrentContext()->AtlasesToDelete.insert(this);
}

void Atlas::cancelDelete() {
    if (secondsBeforeDeleting == -1) return;
    secondsBeforeDeleting = -1;
    GetCurrentContext()->AtlasesToDelete.erase(this);
}

SIMPLEUI_CORE::Texture Atlas::texture() {
    if (pleaseGenerateMipmaps and Mipmaped) {
        SIMPLEUI_CORE::GenTextureMipmaps(tex);
        pleaseGenerateMipmaps = false;
    }
    return tex.texture;
}

SIMPLEUI_CORE::RenderTexture Atlas::renderTexture() {
    if (pleaseGenerateMipmaps and Mipmaped) {
        SIMPLEUI_CORE::GenTextureMipmaps(tex);
        pleaseGenerateMipmaps = false;
    }
    return tex;
}

SIMPLEUI_CORE::Rectangle Atlas::source(const AtlasTexture& t) const {
    return {
        t.position.x,
        (float)tex.texture.height - t.position.y - t.size.y,
        t.size.x,
        -t.size.y
    };
}

void Atlas::remove(AtlasTexture& t) {
    for (int i = 0; i < textures.size(); i++) {
        if (textures[i].id == t.id) {
            textures.erase(textures.begin() + i);
            t.currentAtlas = nullptr;
            break;
        }
    }
    
    std::pair<int, int> s = {t.size.x, t.size.y};
    std::pair<int, int> p = {t.position.x, t.position.y};

    if (t.rectIfFreeSpace.x != -1) {
        s = {t.rectIfFreeSpace.width, t.rectIfFreeSpace.height};
        p = {t.rectIfFreeSpace.x, t.rectIfFreeSpace.y};
    }

    freeSpace.insert({
        s,
        p
    });

    t.rectIfFreeSpace = {-1,-1,-1,-1};

    if (textures.size() == 0) {
        queryDelete();
    }
}

SIMPLEUI_CORE::Rectangle Atlas::checkFreeSpace(int width, int height) {
    for (auto it = freeSpace.lower_bound({width, height}); it != freeSpace.end(); it++) {
        const auto& [size, pos] = *it;
        if (size.second >= height) {
            SIMPLEUI_CORE::Rectangle r = {pos.first, pos.second, size.first, size.second};
            freeSpace.erase(it);
            return r;
        }
    }

    return {-1, -1, -1, -1};
}

void Atlas::copyFrom(const AtlasTexture& t, const SIMPLEUI_CORE::Texture& src) {
    #ifndef GLES30
        if (t.currentAtlas != this or !t.id or !src.id) return;
        glCopyImageSubData(
            src.id, GL_TEXTURE_2D, 0, 0, 0, 0,
            tex.texture.id, GL_TEXTURE_2D, 0,
            static_cast<GLint>(t.position.x), static_cast<GLint>(t.position.y), 0,
            static_cast<GLsizei>(t.size.x), static_cast<GLsizei>(t.size.y), 1
        );
        pleaseGenerateMipmaps = true;
    #else
        if (t.currentAtlas != this or !t.id or !src.id) return;
        SIMPLEUI_CORE::CopyTextureRegion(
            src.id, tex.texture.id,
            static_cast<int>(t.position.x), static_cast<int>(t.position.y),
            static_cast<int>(t.size.x), static_cast<int>(t.size.y)
        );
        pleaseGenerateMipmaps = true;
    #endif
}

void Atlas::update(AtlasTexture& t, const SIMPLEUI_CORE::Image& img) {
    if (t.currentAtlas != this or !img.data) return;
    if (img.width <= 0 or img.height <= 0) return;
    if (img.width > t.size.x or img.height > t.size.y) return;

    SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { t.position.x, t.position.y, static_cast<float>(img.width), static_cast<float>(img.height) }, img.data);
    pleaseGenerateMipmaps = true;
}

AtlasTexture Atlas::reserve(int w, int h) {
    if (w <= 0 or h <= 0) return { 0 };
    if (!impl) return {};
    
    if (w + padding * 2 > tex.texture.width or h + padding * 2 > tex.texture.height) return { 0 };
    stbrp_rect r{};
    r.w = w + padding * 2;
    r.h = h + padding * 2;
    if (!stbrp_pack_rects(&impl->ctx, &r, 1)) {
        SIMPLEUI_CORE::Rectangle rec = checkFreeSpace(w, h);
        if (rec.x == -1) return {0};

        AtlasTexture att{ GetCurrentContext()->atlasTextureId++, { static_cast<float>(rec.x), static_cast<float>(rec.y) }, { static_cast<float>(w), static_cast<float>(h) }, this, rec };
        textures.push_back(att);
        cancelDelete();
        return att;
    }

    AtlasTexture att{ GetCurrentContext()->atlasTextureId++, { static_cast<float>(r.x + padding), static_cast<float>(r.y + padding) }, { static_cast<float>(w), static_cast<float>(h) }, this };
    textures.push_back(att);
    cancelDelete();
    return att;
}

void Atlas::write(const AtlasTexture& t, const unsigned char* rgba) {
    SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { t.position.x, t.position.y, t.size.x, t.size.y }, rgba);
    pleaseGenerateMipmaps = true;
}

SIMPLEUI_CORE::Rectangle Atlas::rawSource(const AtlasTexture& t) const {
    return { t.position.x, t.position.y, t.size.x, t.size.y };
}

AtlasTexture Atlas::add(const SIMPLEUI_CORE::Image& img) {
    if (!img.data or img.width <= 0 or img.height <= 0) return { 0 };
    if (!impl) {
        return {};
    }

    stbrp_rect r{};
    r.w = img.width + padding * 2;
    r.h = img.height + padding * 2;
    if (!stbrp_pack_rects(&impl->ctx, &r, 1)) {
        SIMPLEUI_CORE::Rectangle rec = checkFreeSpace(img.width, img.height);
        if (rec.x == -1) return {0};

        SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { static_cast<float>(rec.x), static_cast<float>(rec.y), static_cast<float>(img.width), static_cast<float>(img.height) }, img.data);
        pleaseGenerateMipmaps = true;

        AtlasTexture att{ GetCurrentContext()->atlasTextureId++, { static_cast<float>(rec.x), static_cast<float>(rec.y) }, { static_cast<float>(img.width), static_cast<float>(img.height) }, this, rec };
        textures.push_back(att);
        cancelDelete();
        return att;
    }

    int x = r.x + padding;
    int y = r.y + padding;

    SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { static_cast<float>(x), static_cast<float>(y), static_cast<float>(img.width), static_cast<float>(img.height) }, img.data);
    pleaseGenerateMipmaps = true;

    AtlasTexture att{ GetCurrentContext()->atlasTextureId++, { static_cast<float>(x), static_cast<float>(y) }, { static_cast<float>(img.width), static_cast<float>(img.height) }, this };
    textures.push_back(att);
    cancelDelete();
    return att;
}

AtlasTexture Atlas::add(int width, int height) {
    if (width <= 0 or height <= 0) return { 0 };
    if (!impl) return {};

    stbrp_rect r{};
    r.w = width + padding * 2;
    r.h = height + padding * 2;
    if (!stbrp_pack_rects(&impl->ctx, &r, 1)) {
        SIMPLEUI_CORE::Rectangle rec = checkFreeSpace(width, height);
        if (rec.x == -1) return {0};

        AtlasTexture att{ GetCurrentContext()->atlasTextureId++, { static_cast<float>(rec.x), static_cast<float>(rec.y) }, { static_cast<float>(width), static_cast<float>(height) }, this, rec };
        textures.push_back(att);
        cancelDelete();
        return att;
    }

    int x = r.x + padding;
    int y = r.y + padding;

    AtlasTexture att{ GetCurrentContext()->atlasTextureId++, { static_cast<float>(x), static_cast<float>(y) }, { static_cast<float>(width), static_cast<float>(height) }, this };
    textures.push_back(att);
    cancelDelete();
    return att;
}

Atlas::Atlas(int size, bool m, int pad) : Mipmaped(m), padding(pad) {
    tex = SIMPLEUI_CORE::LoadRenderTexture(size, size);
    if (tex.id) {
        loaded = true;

        impl = new AtlasImpl;

        impl->nodes.resize(size);
        SIMPLEUI_CORE::SetTextureFilter(tex.texture, SIMPLEUI_CORE::FILTER_BILINEAR);
        SIMPLEUI_CORE::SetTextureWrap(tex.texture, SIMPLEUI_CORE::WRAP_CLAMP);
        SUI_LOG(SIMPLEUI_LOG::Info, "Loaded new render texture for atlas (" << size << "x" << size << ")");
        stbrp_init_target(&impl->ctx, size, size, impl->nodes.data(), (int)impl->nodes.size());
        GetCurrentContext()->AtlasArray.push_back(this);
    } else {
        SUI_LOG(SIMPLEUI_LOG::Error, "Cannot load atlas with size " << size << "x" << size);
    }
}

Atlas::~Atlas() {
    SIMPLEUI_CONTEXT* c = GetCurrentContext();
    c->AtlasesToDelete.erase(this);
    if (c->GlyphAtlas == this) c->GlyphAtlas = nullptr;

    SUI_LOG(SIMPLEUI_LOG::Warn, "Unloaded atlas [" << tex.id << "] (" << tex.texture.width << "x" << tex.texture.height << ")");

    if (impl) delete impl;

    SIMPLEUI_CORE::UnloadRenderTexture(tex);

    auto& arr = c->AtlasArray;
    arr.erase(std::remove(arr.begin(), arr.end(), this), arr.end());
}

bool BeginAtlasDraw(const AtlasTexture& t) {
	if (!t.id or !t.currentAtlas or t.size.x <= 0.0f or t.size.y <= 0.0f) return false;

	int reqW = static_cast<int>(std::ceilf(t.size.x));
	int reqH = static_cast<int>(std::ceilf(t.size.y));

	auto& scratch = GetCurrentContext()->atlasScratch;
	if (!scratch.id or scratch.texture.width < reqW or scratch.texture.height < reqH) {
		int newW = std::max(reqW, scratch.texture.width);
		int newH = std::max(reqH, scratch.texture.height);
		if (scratch.id) SIMPLEUI_CORE::UnloadRenderTexture(scratch);
		scratch = SIMPLEUI_CORE::LoadRenderTexture(newW, newH);
		if (!scratch.id) return false;
	}

	SIMPLEUI_GRAPHICS_WRAPS::StopClipping();
	SIMPLEUI_GRAPHICS_WRAPS::BeginTextureMode(scratch);

	glEnable(GL_SCISSOR_TEST);
	glScissor(0, 0, reqW, reqH);
	SIMPLEUI_CORE::ClearBackground(SIMPLEUI_CORE::BLANK);
	return true;
}

void EndAtlasDraw(const AtlasTexture& t) {
	FlushRectanglesBatch();
	glDisable(GL_SCISSOR_TEST);
	SIMPLEUI_GRAPHICS_WRAPS::EndTextureMode();
	SIMPLEUI_GRAPHICS_WRAPS::ResumeClipping();

	if (t.id and t.currentAtlas and GetCurrentContext()->atlasScratch.id) {
		t.currentAtlas->copyFrom(t, GetCurrentContext()->atlasScratch.texture);
	}
}

AtlasTexture LoadTextureOnAtlas(const SIMPLEUI_CORE::Image& image, bool mipmaped, int sizeOfAtlas) {
    if (image.width <= 0 or image.height <= 0) return {};
	if (sizeOfAtlas > MAX_TEXTURE_LIMIT or image.width > MAX_TEXTURE_LIMIT or image.height > MAX_TEXTURE_LIMIT) return {};
	
	for (Atlas* atlas : GetCurrentContext()->AtlasArray) {
        if (mipmaped != atlas->Mipmaped) continue;
		AtlasTexture t = atlas->add(image);
		if (t.id) return t;
	}

	for (int size = sizeOfAtlas; size <= MAX_TEXTURE_LIMIT; size *= 2) {
		if (size < image.width or size < image.height) continue;
		Atlas* atlas = new Atlas(size, mipmaped);

        if (!atlas->loaded) {
			SUI_LOG(SIMPLEUI_LOG::Error, "Atlas cannot be created with size " << size << "x" << size << ".");
			delete atlas;
			return {};
		}

		AtlasTexture t = atlas->add(image);
		if (t.id) return t;

		SUI_LOG(SIMPLEUI_LOG::Warn, "Image cannot be placed on atlas " << size << "x" << size << ".");
		delete atlas;
	}

	return {};
}

AtlasTexture LoadRenderTextureOnAtlas(int width, int height, bool mipmaped, int sizeOfAtlas) {
    if (width <= 0 or height <= 0) return {};
	if (sizeOfAtlas > MAX_TEXTURE_LIMIT or width > MAX_TEXTURE_LIMIT or height > MAX_TEXTURE_LIMIT) return {};

	for (Atlas* atlas : GetCurrentContext()->AtlasArray) {
        if (mipmaped != atlas->Mipmaped) continue;
		AtlasTexture t = atlas->add(width, height);
		if (t.id) return t;
	}

	for (int size = sizeOfAtlas; size <= MAX_TEXTURE_LIMIT; size *= 2) {
		if (size < width or size < height) continue;
		Atlas* atlas = new Atlas(size, mipmaped);

		if (!atlas->loaded) {
			SUI_LOG(SIMPLEUI_LOG::Error, "Atlas cannot be created with size " << size << "x" << size << ".");
			delete atlas;
			return {};
		}

		AtlasTexture t = atlas->add(width, height);
		if (t.id) return t;

		SUI_LOG(SIMPLEUI_LOG::Warn, "Image cannot be placed on atlas " << size << "x" << size << ".");
		delete atlas;
	}

	return {};
}

void UnloadTextureFromAtlas(AtlasTexture& t) {
	if (t.currentAtlas and t.id) {
		t.currentAtlas->remove(t);
		t.currentAtlas = nullptr;
		t.id = 0;
	}
}

void LoadImage(const std::string& name, const std::string& path) {
	GetCurrentContext()->imagesLoadingMtx.lock();

	if (SIMPLEUI_CORE::IsWindowReady()) {
		SIMPLEUI_CORE::Image img = SIMPLEUI_CORE::LoadImage(path.c_str());
		AtlasTexture tex = LoadTextureOnAtlas(img, true);
		GetCurrentContext()->loadedImages.insert({ name, {img, tex} });
	} else {
		if (GetCurrentContext()->pendingImages.find(name) != GetCurrentContext()->pendingImages.end()) {
			GetCurrentContext()->imagesLoadingMtx.unlock();
			SUI_LOG(SIMPLEUI_LOG::Warn, "Image: " << name << " already exists");
			return;
		}

		SIMPLEUI_CORE::Image img = SIMPLEUI_CORE::LoadImage(path.c_str());
		if (!img.data) {
			GetCurrentContext()->imagesLoadingMtx.unlock();
			SUI_LOG(SIMPLEUI_LOG::Warn, "Image: " << name << " error while loading");
			return;
		}

		GetCurrentContext()->pendingImages.insert({ name, img });
	}

	GetCurrentContext()->imagesLoadingMtx.unlock();
}

void UnloadImage(const std::string& name) {
	GetCurrentContext()->imagesLoadingMtx.lock();

	auto it = GetCurrentContext()->loadedImages.find(name);
	if (it != GetCurrentContext()->loadedImages.end()) {
		SIMPLEUI_CORE::UnloadImage(it->second.first);
		UnloadTextureFromAtlas(it->second.second);
		GetCurrentContext()->loadedImages.erase(it);
	}

	auto it1 = GetCurrentContext()->pendingImages.find(name);
	if (it1 != GetCurrentContext()->pendingImages.end()) {
		SIMPLEUI_CORE::UnloadImage(it1->second);
		GetCurrentContext()->pendingImages.erase(it1);
	}

	GetCurrentContext()->imagesLoadingMtx.unlock();
}

std::pair<SIMPLEUI_CORE::Image, AtlasTexture> GetImage(const std::string& name) {
	if (name == "") { return {}; }

	GetCurrentContext()->imagesLoadingMtx.lock();
	auto it = GetCurrentContext()->loadedImages.find(name);
	if (it != GetCurrentContext()->loadedImages.end()) {
		GetCurrentContext()->imagesLoadingMtx.unlock();
		return it->second;
	}

	auto it1 = GetCurrentContext()->pendingImages.find(name);
	if (it1 != GetCurrentContext()->pendingImages.end()) {
		GetCurrentContext()->imagesLoadingMtx.unlock();
		return { it1->second, AtlasTexture{} };
	}
	GetCurrentContext()->imagesLoadingMtx.unlock();

	return {};
}

int LoadNewShaderFromMemory(const char* vs, const char* fs) {
	GetCurrentContext()->shaders.emplace(GetCurrentContext()->shadersCur, SIMPLEUI_CORE::LoadShaderFromMemory(vs, fs));
	return GetCurrentContext()->shadersCur++;
}

SIMPLEUI_CORE::Shader GetShader(int id) {
	auto it = GetCurrentContext()->shaders.find(id);
	if (it == GetCurrentContext()->shaders.end()) {
		SUI_LOG(SIMPLEUI_LOG::Warn, "Shader: " << id << " was not found");
		throw std::runtime_error("GetShader runtime error");
	}
	return it->second;
}

void UnloadShader(int id) {
	SIMPLEUI_CORE::Shader sh = GetShader(id);
	SIMPLEUI_CORE::UnloadShader(sh);
}


//!////////////////////////////////////////////////////////////
//!              FREE_TYPE AND FONTS PART                    //
//!////////////////////////////////////////////////////////////


AtlasTexture FT_TextManagement::AllocGlyph(int w, int h) {
    if (GetCurrentContext()->GlyphAtlas) {
        AtlasTexture t = GetCurrentContext()->GlyphAtlas->reserve(w, h);
        if (t.id) return t;
    }
    for (Atlas* a : GetCurrentContext()->AtlasArray) {
        AtlasTexture t = a->reserve(w, h);
        if (t.id) { GetCurrentContext()->GlyphAtlas = a; return t; }
    }
    Atlas* a = new Atlas(DEFAULT_ATLAS_SIZE, true);
    if (!a->loaded) { delete a; return { 0 }; }
    GetCurrentContext()->GlyphAtlas = a;
    return a->reserve(w, h);
}

struct FT_TextManagement::FT_Font::FT_FontImpl {
    FT_Library lib_ = nullptr;
    hb_buffer_t* buf_ = nullptr;
    std::vector<hb_font_t*> hb_;
    std::vector<FT_Face> faces_{};
};

float FT_TextManagement::FT_Font::ApplySize(int faceIdx, int size) {
    if (activeSizes_[faceIdx] == size) {
        return activeScales_[faceIdx];
    }

    if (!impl) return 1.0f;

    FT_Face face = impl->faces_[faceIdx];
    float scale = 1.0f;

    if (FT_IS_SCALABLE(face)) {
        FT_Set_Pixel_Sizes(face, 0, (FT_UInt)size);
    } else if (face->num_fixed_sizes > 0) {
        int best = 0;
        float bestDiff = 1e9f;
        for (int i = 0; i < face->num_fixed_sizes; i++) {
            float d = std::fabs(face->available_sizes[i].y_ppem / 64.0f - size);
            if (d < bestDiff) { bestDiff = d; best = i; }
        }
        FT_Select_Size(face, best);
        float ppem = (float)face->size->metrics.y_ppem;
        scale = ppem > 0 ? size / ppem : 1.0f;
    }

    hb_ft_font_changed(impl->hb_[faceIdx]);
    activeSizes_[faceIdx] = size;
    activeScales_[faceIdx] = scale;
    return scale;
}

uint64_t FT_TextManagement::FT_Font::Key(int face, unsigned int gid) {
    return ((uint64_t)face << 32) | gid;
}

bool FT_TextManagement::FT_Font::Joins(int cp) {
    return (cp >= 0x1F3FB and cp <= 0x1F3FF) or cp == 0x200D or cp == 0xFE0F or cp == 0xFE0E or cp == 0x20E3 or (cp >= 0xE0020 and cp <= 0xE007F);
}

bool FT_TextManagement::FT_Font::IsRI(int cp) { return cp >= 0x1F1E6 and cp <= 0x1F1FF; }

int FT_TextManagement::FT_Font::PickFace(int cp) {
    if (!impl) return 0;

    for (size_t i = 0; i < impl->faces_.size(); i++)
        if (FT_Get_Char_Index(impl->faces_[i], (FT_ULong)cp)) return (int)i;
    return 0;
}

int FT_TextManagement::FT_Font::NextCluster(const int* cps, int count, int i, int& faceOut) {
    faceOut = PickFace(cps[i]);
    int j = i + 1;
    while (j < count and (Joins(cps[j]) or cps[j - 1] == 0x200D or (IsRI(cps[i]) and j == i + 1 and IsRI(cps[j])))) j++;
    return j;
}

FT_TextManagement::Glyph FT_TextManagement::FT_Font::Rasterize(int f, unsigned int gid) {
    if (!impl) return {};

    FT_Face face = impl->faces_[f];
    float scale = ApplySize(f, baseSize_);
    int flags = FT_LOAD_RENDER;
    if (FT_HAS_COLOR(face)) flags |= FT_LOAD_COLOR;
    if (FT_Load_Glyph(face, gid, flags)) return {};

    FT_GlyphSlot slot = face->glyph;
    FT_Bitmap& bm = slot->bitmap;

    FT_TextManagement::Glyph g;
    g.scale = scale;
    g.advance = (slot->advance.x / 64.0f) * scale;
    g.xoff = slot->bitmap_left * scale;
    g.yoff = -slot->bitmap_top * scale;

    int w = (int)bm.width;
    int h = (int)bm.rows;
    if (w == 0 or h == 0) return g;

    bool bgra = bm.pixel_mode == FT_PIXEL_MODE_BGRA;
    if (!bgra and bm.pixel_mode != FT_PIXEL_MODE_GRAY) return g;
    g.color = bgra;

    AtlasTexture at = AllocGlyph(w, h);
    if (!at.id) return g;

    size_t needed = (size_t)w * h * 4;
    if (scratchRgba_.size() < needed) scratchRgba_.resize(needed);

    int pitch = std::abs(bm.pitch);
    for (int y = 0; y < h; y++) {
        const unsigned char* row = bm.buffer + (size_t)y * pitch;
        unsigned char* out = scratchRgba_.data() + (size_t)y * w * 4;
        for (int x = 0; x < w; x++) {
            if (bgra) {
                unsigned char alpha = row[x * 4 + 3];
                out[x * 4 + 0] = alpha ? (unsigned char)std::min(255, row[x * 4 + 2] * 255 / alpha) : 0;
                out[x * 4 + 1] = alpha ? (unsigned char)std::min(255, row[x * 4 + 1] * 255 / alpha) : 0;
                out[x * 4 + 2] = alpha ? (unsigned char)std::min(255, row[x * 4 + 0] * 255 / alpha) : 0;
                out[x * 4 + 3] = alpha;
            } else {
                out[x * 4 + 0] = 255;
                out[x * 4 + 1] = 255;
                out[x * 4 + 2] = 255;
                out[x * 4 + 3] = row[x];
            }
        }
    }

    Atlas* atlas = at.currentAtlas;
    atlas->write(at, scratchRgba_.data());

    g.atlas = atlas;
    g.tex = at;
    g.src = atlas->rawSource(at);
    return g;
}

FT_TextManagement::FT_Font::FT_Font(const std::vector<std::string>& paths, int size) : baseSize_(size) {
    impl = new FT_FontImpl;

    FT_Error ft_err = FT_Init_FreeType(&impl->lib_);
    if (ft_err != FT_Err_Ok) throw std::runtime_error("Failed to initialize FreeType");

    impl->buf_ = hb_buffer_create();
    layouts.reserve(4096);
    for (const std::string& p : paths) AddFace(p);
}

FT_TextManagement::FT_Font::FT_Font(FT_Font&& o) noexcept : impl(o.impl),
    fontData_(std::move(o.fontData_)),
    activeSizes_(std::move(o.activeSizes_)), activeScales_(std::move(o.activeScales_)),
    scratchRgba_(std::move(o.scratchRgba_)),
    baseSize_(o.baseSize_),
    glyphs_(std::move(o.glyphs_)),
    baseline_(o.baseline_), lineH_(o.lineH_), metricsReady_(o.metricsReady_),
    layouts(std::move(o.layouts)), shScratch(std::move(o.shScratch)) {
    
    o.impl = nullptr;
}

FT_TextManagement::FT_Font::~FT_Font() {
    if (!impl) return;

    for (auto f : impl->hb_) hb_font_destroy(f);
    if (impl->buf_) hb_buffer_destroy(impl->buf_);
    for (FT_Face f : impl->faces_) FT_Done_Face(f);
    if (impl->lib_) FT_Done_FreeType(impl->lib_);
}

bool FT_TextManagement::FT_Font::AddFace(const std::string& path) {
    if (!impl) return false;

    std::vector<unsigned char> data;
    if (!SIMPLEUI_CORE::ReadAsset(path, data)) return false;
    FT_Face face;
    if (FT_New_Memory_Face(impl->lib_, data.data(), (FT_Long)data.size(), 0, &face)) return false;
    fontData_.push_back(std::move(data));
    impl->faces_.push_back(face);
    activeSizes_.push_back(-1);
    activeScales_.push_back(1.0f);
    hb_font_t* h = hb_ft_font_create_referenced(face);
    hb_ft_font_set_load_flags(h, FT_LOAD_DEFAULT | FT_LOAD_COLOR);
    impl->hb_.push_back(h);
    return true;
}

void FT_TextManagement::FT_Font::ShapeBase(const int* cps, int count, std::vector<Shaped>& out) {
    if (count <= 0) return;
    if (!impl) return;

    int i = 0;
    while (i < count) {
        int face = 0;
        int j = NextCluster(cps, count, i, face);
        while (j < count) {
            int nextFace = 0;
            int nextJ = NextCluster(cps, count, j, nextFace);
            if (nextFace != face) break;
            j = nextJ;
        }

        float scale = ApplySize(face, baseSize_);

        hb_buffer_clear_contents(impl->buf_);
        hb_buffer_add_codepoints(impl->buf_, (const uint32_t*)cps, count, i, j - i);
        hb_buffer_guess_segment_properties(impl->buf_);
        hb_shape(impl->hb_[face], impl->buf_, nullptr, 0);

        unsigned n;
        hb_glyph_info_t* inf = hb_buffer_get_glyph_infos(impl->buf_, &n);
        hb_glyph_position_t* ps = hb_buffer_get_glyph_positions(impl->buf_, &n);
        for (unsigned k = 0; k < n; k++) {
            out.push_back({
                face,
                inf[k].codepoint,
                (ps[k].x_offset / 64.0f) * scale,
                -(ps[k].y_offset / 64.0f) * scale,
                (ps[k].x_advance / 64.0f) * scale
            });
        }
        i = j;
    }
}

bool FT_TextManagement::FT_Font::Valid() const { 
    if (!impl) return false;

    return !impl->faces_.empty(); 
}
float FT_TextManagement::FT_Font::BaseBaseline() { InitMetrics(); return baseline_; }
float FT_TextManagement::FT_Font::BaseLineHeight() { InitMetrics(); return lineH_; }

void FT_TextManagement::FT_Font::InitMetrics() {
    if (!impl) return;

    if (metricsReady_ or impl->faces_.empty()) return;
    float s = ApplySize(0, baseSize_);
    baseline_ = (impl->faces_[0]->size->metrics.ascender / 64.0f) * s;
    lineH_ = (impl->faces_[0]->size->metrics.height / 64.0f) * s;
    metricsReady_ = true;
}

const FT_TextManagement::Glyph& FT_TextManagement::FT_Font::GetBase(int face, unsigned int gid) {
    uint64_t k = Key(face, gid);
    auto it = glyphs_.find(k);
    if (it != glyphs_.end()) return it->second;
    return glyphs_.emplace(k, Rasterize(face, gid)).first->second;
}

int FT_TextManagement::FT_Font::BaseSize() const { return baseSize_; }

bool FT_TextManagement::CreateFont(const std::string& name, const std::vector<std::string>& paths, int size) {
    if (GetCurrentContext()->FontsIndexes.find(name) != GetCurrentContext()->FontsIndexes.end()) return false;

    GetCurrentContext()->Fonts.emplace_back(paths, size);
    if (!GetCurrentContext()->Fonts.back().Valid()) {
        GetCurrentContext()->Fonts.pop_back();
        SUI_LOG(SIMPLEUI_LOG::Error, "Font \"" << name << "\" failed to load");
        return false;
    }

    GetCurrentContext()->FontsIndexes.insert({ name, (int)GetCurrentContext()->Fonts.size() - 1 });
    return true;
}

std::shared_ptr<const FT_TextManagement::LineLayout> FT_TextManagement::GetLine(FT_TextManagement::FT_Font& font, std::string_view sv) {
    uint64_t h = std::hash<std::string_view>{}(sv);
    auto& m = font.lineCache;
    auto it = m.find(h);
    if (it != m.end() and it->second->text == sv) return it->second;

    if (m.size() > 65536) m.clear();

    auto ptr = std::make_shared<LineLayout>();
    m[h] = ptr;
    LineLayout& ln = *ptr;
    ln.text.assign(sv.data(), sv.size());
    ln.quads.clear();
    ln.w = 0;
    ln.count = 0;

    std::string tmp(sv);
    int count = 0;
    int* cps = SIMPLEUI_CORE::LoadCodepoints(tmp.c_str(), &count);
    float base = font.BaseBaseline();
    std::vector<Shaped>& sh = font.shScratch;

    sh.clear();
    if (count > 0) font.ShapeBase(cps, count, sh);

    ln.quads.reserve(sh.size());
    float x = 0;
    int col = 0;
    for (const Shaped& s : sh) {
        const Glyph& g = font.GetBase(s.face, s.gid);
        if (g.src.width > 0 and g.atlas) {
            ln.quads.push_back({
                g.src,
                x + s.x + g.xoff,
                base + s.y + g.yoff,
                g.src.width * g.scale,
                g.src.height * g.scale,
                col,
                g.color,
                g.atlas
            });
        }
        x += s.adv;
        col++;
    }
    ln.w = x;
    ln.count = (int)sh.size();

    SIMPLEUI_CORE::UnloadCodepoints(cps);
    return ptr;
}

static void PatchLayout(FT_TextManagement::FT_Font& font, FT_TextManagement::Layout& L, std::string_view sv) {
    using FT_TextManagement::LineSpan;

    const std::string_view old = L.text;
    const size_t common = std::min(old.size(), sv.size());

    size_t p = 0;
    while (p + 4096 <= common and std::memcmp(old.data() + p, sv.data() + p, 4096) == 0) p += 4096;
    while (p < common and old[p] == sv[p]) p++;

    const size_t limit = common - p;
    size_t s = 0;
    while (s + 4096 <= limit and std::memcmp(old.data() + old.size() - s - 4096, sv.data() + sv.size() - s - 4096, 4096) == 0) s += 4096;
    while (s < limit and old[old.size() - 1 - s] == sv[sv.size() - 1 - s]) s++;

    auto after = [&](size_t v) {
        return static_cast<size_t>(std::upper_bound(L.lines.begin(), L.lines.end(), v, [](size_t a, const LineSpan& l) { return a < l.begin; }) - L.lines.begin());
    };

    const size_t n = L.lines.size();
    const size_t first = n ? after(p) - 1 : 0;
    const size_t tail = after(old.size() - s);
    const ptrdiff_t delta = static_cast<ptrdiff_t>(sv.size()) - static_cast<ptrdiff_t>(old.size());
    const size_t stop = tail < n ? L.lines[tail].begin + delta - 1 : sv.size();
    const int oldTailQuad = tail < n ? L.lines[tail].quadStart : 0;

    std::vector<LineSpan> fresh;
    size_t pos = n ? L.lines[first].begin : 0;
    int quad = n ? L.lines[first].quadStart : 0;

    while (true) {
        size_t end = sv.find('\n', pos);
        if (end == std::string_view::npos or end > stop) end = stop;
        auto line = FT_TextManagement::GetLine(font, sv.substr(pos, end - pos));
        const int count = static_cast<int>(line->quads.size());
        fresh.push_back({ std::move(line), quad, pos });
        quad += count;
        if (end >= stop) break;
        pos = end + 1;
    }

    for (size_t i = tail; i < n; i++) {
        L.lines[i].quadStart += quad - oldTailQuad;
        L.lines[i].begin += delta;
    }

    L.lines.erase(L.lines.begin() + first, L.lines.begin() + tail);
    L.lines.insert(L.lines.begin() + first, std::make_move_iterator(fresh.begin()), std::make_move_iterator(fresh.end()));
    L.text.assign(sv);
}

const FT_TextManagement::Layout& FT_TextManagement::GetLayout(FT_TextManagement::FT_Font& font, const char* text) {
    std::string_view sv(text ? text : "");
    uint64_t h = std::hash<std::string_view>{}(sv);

    bool big = sv.size() > 4096;
    auto& m = big ? font.bigLayouts : font.layouts;
    auto it = m.find(h);
    if (it != m.end() and it->second.text == sv) return it->second;

    if (big) {
        auto node = m.extract(font.lastBigKey);
        font.lastBigKey = h;
        if (!node.empty()) {
            node.key() = h;
            PatchLayout(font, node.mapped(), sv);
            return m.insert(std::move(node)).position->second;
        }
        if (m.size() >= 8) m.erase(m.begin());
    } else if (m.size() > 32768) {
        m.clear();
    }

    Layout& L = m[h];
    L.text.clear();
    L.lines.clear();
    L.baseLineH = font.BaseLineHeight();
    PatchLayout(font, L, sv);
    return L;
}

SIMPLEUI_CORE::Vector2 FT_TextManagement::MeasureTextEx(FT_TextManagement::FT_Font& font, const char* text, float size, int spacing) {
    const Layout& L = GetLayout(font, text);
    float s = size / static_cast<float>(font.BaseSize());
    float maxW = 0.0f;
    for (const LineSpan& span : L.lines) {
        const LineLayout& ln = *span.line;
        float w = ln.count > 0 ? (ln.w * s + static_cast<float>(ln.count - 1) * spacing) : 0.0f;
        if (w > maxW) maxW = w;
    }
    return { maxW, static_cast<float>(L.lines.size()) * L.baseLineH * s };
}

void FT_TextManagement::DrawTextEx(FT_TextManagement::FT_Font& font, const char* text, 
    SIMPLEUI_CORE::Vector2 pos, float fontSize, int spacing, SIMPLEUI_CORE::Color tint, 
    std::vector<SIMPLEUI_CORE::Color>* c, TexturedTextLabelData* textlabeldata) {
    const Layout& L = GetLayout(font, text);
    SIMPLEUI_CORE::Color colorTint = { 255, 255, 255, tint.a };
    float s = fontSize / static_cast<float>(font.BaseSize());

    int first = 0;
    int last = static_cast<int>(L.lines.size()) - 1;

    if (textlabeldata and textlabeldata->Rotation == 0.0f) {
        float lh = L.baseLineH * s;
        if (lh > 0) {
            float top = textlabeldata->RealPos.y;
            float bottom = top + textlabeldata->RealSize.y;
            first = std::max(first, static_cast<int>(std::floor((top - pos.y) / lh)) - 1);
            last = std::min(last, static_cast<int>(std::floor((bottom - pos.y) / lh)) + 1);
        }
    }

    Atlas* lastAtlas = nullptr;
    SIMPLEUI_CORE::Texture tex{};

    for (int n = first; n <= last; n++) {
        const LineSpan& span = L.lines[n];
        size_t i = span.quadStart;

        for (const Quad& q : span.line->quads) {
            if (q.atlas != lastAtlas) { lastAtlas = q.atlas; tex = lastAtlas->texture(); }

            SIMPLEUI_CORE::Rectangle dst = {
                pos.x + q.ox * s + static_cast<float>(q.col) * spacing,
                pos.y + (q.oy + n * L.baseLineH) * s,
                q.w * s,
                q.h * s
            };

            SIMPLEUI_CORE::Color symbolColor = q.color ? colorTint : tint;
            if (c and i < c->size()) symbolColor = (*c)[i];
            i++;

            if (textlabeldata) {
                SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, textlabeldata->RealPos, textlabeldata->RealSize, q.src, dst, textlabeldata->Origin, textlabeldata->Rotation, symbolColor, textlabeldata->Roundness);
            } else {
                SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, { dst.x, dst.y }, { dst.width, dst.height }, q.src, dst, { 0, 0 }, 0, symbolColor, 0);
            }
        }
    }
}

void SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(FT_TextManagement::FT_Font& font, const char* text, SIMPLEUI_CORE::Vector2 pos, float fontSize, int spacing, SIMPLEUI_CORE::Color tint, std::vector<SIMPLEUI_CORE::Color>* c, TexturedTextLabelData* data) {
    FT_TextManagement::DrawTextEx(font, text, pos, fontSize, spacing, tint, c, data);
}

void SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(AtlasTexture t, SIMPLEUI_CORE::Vector2 pos, 
    SIMPLEUI_CORE::Vector2 size, SIMPLEUI_CORE::Rectangle s, SIMPLEUI_CORE::Rectangle d, 
    SIMPLEUI_CORE::Vector2 o, float r, SIMPLEUI_CORE::Color c, float rou, 
    int ImgGradI, int ImgGradR) {
    if (!t.currentAtlas) return;

    SIMPLEUI_CORE::Texture tex = t.currentAtlas->texture();
    SIMPLEUI_CORE::Rectangle src = { t.position.x + s.x, t.position.y + s.y, s.width, s.height };

    SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, pos, size, src, d, o, r, c, rou, ImgGradI, ImgGradR);
}

void CreateFont(const std::string& name, const std::string& path, int size) {
	if (SIMPLEUI_CORE::IsWindowReady()) {
		FT_TextManagement::CreateFont(name, {path}, size);
	} else {
		GetCurrentContext()->queuedFonts.emplace_back(name, path, size);
	}
}

void CreateFont(const std::string& name, const std::vector<std::string>& paths, int size) {
	if (paths.empty()) return;

	if (SIMPLEUI_CORE::IsWindowReady()) {
		FT_TextManagement::CreateFont(name, paths, size);
	} else {
		GetCurrentContext()->queuedFontsV.emplace_back(name, paths, size);
	}
}

FT_TextManagement::FT_Font& getFont(int index) {
	if (index < 0 or index >= GetCurrentContext()->Fonts.size()) index = 0;
	return GetCurrentContext()->Fonts[index];
}

int getFontIndex(const std::string& name) {
	auto it = GetCurrentContext()->FontsIndexes.find(name);
	if (it != GetCurrentContext()->FontsIndexes.end())
		return it->second;

	return GetCurrentContext()->FontsIndexes.find(GetCurrentContext()->BASIC_FONT_NAME)->second;
}

//!////////////////////////////////////////////////////////////
//!                        GRADIENTS PART                    //
//!////////////////////////////////////////////////////////////


SIMPLEUI_CORE::Color GradientData::LerpColor(const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& k, float t) {
    if (k.empty()) return SIMPLEUI_CORE::Color{255, 255, 255, 255};
    if (t <= k.front().first) return k.front().second;
    if (t >= k.back().first) return k.back().second;
    size_t i = 1;
    while (k[i].first < t) i++;
    const auto& [t0, c0] = k[i - 1];
    const auto& [t1, c1] = k[i];
    float f = (t - t0) / (t1 - t0);
    auto mix = [f](uint8_t a, uint8_t b) {
        return static_cast<uint8_t>(a + (b - a) * f + 0.5f);
    };
    return SIMPLEUI_CORE::Color{mix(c0.r, c1.r), mix(c0.g, c1.g), mix(c0.b, c1.b), mix(c0.a, c1.a)};
}

float GradientData::LerpTransparancies(const std::vector<std::pair<float, float>>& k, float t) {
    if (k.empty()) return 0.0f;
    if (t <= k.front().first) return k.front().second;
    if (t >= k.back().first) return k.back().second;
    size_t i = 1;
    while (k[i].first < t) i++;
    const auto& [t0, a0] = k[i - 1];
    const auto& [t1, a1] = k[i];
    return a0 + (a1 - a0) * (t - t0) / (t1 - t0);
}

std::vector<SIMPLEUI_CORE::Color> GradientData::BuildPixels() const {
    const size_t n = std::max(colors.size(), transparencies.size());
    std::vector<SIMPLEUI_CORE::Color> px(n);
    for (size_t i = 0; i < n; i++) {
        float t = n > 1 ? static_cast<float>(i) / (n - 1) : 0.0f;
        SIMPLEUI_CORE::Color c = LerpColor(colors, t);
        float tr = std::clamp(LerpTransparancies(transparencies, t), 0.0f, 1.0f);
        c.a = static_cast<uint8_t>(c.a * (1.0f - tr) + 0.5f);
        px[i] = c;
    }
    return px;
}

void GradientData::UpdateTexture() {
    needUpdate = false;
    std::vector<SIMPLEUI_CORE::Color> px = BuildPixels();
    SIMPLEUI_CORE::Image img{};
    img.data = px.data();
    img.width = (int)px.size();
    img.height = 1;
    
    if (tex.id and tex.currentAtlas) {
        if (tex.size.x < img.width or tex.size.y < img.height) {
            UnloadTextureFromAtlas(tex);
            
            tex = LoadTextureOnAtlas(img, false);
        } else {
            tex.currentAtlas->update(tex, img);
        }
    } else {
        tex = LoadTextureOnAtlas(img, false);
    }
}

const AtlasTexture& GradientData::Texture() {
    if (needUpdate) UpdateTexture();
    return tex;
}

GradientData::~GradientData() {
    if (tex.id and tex.currentAtlas) {
        UnloadTextureFromAtlas(tex);
    }
}

void sortGradientC(std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC) {
    std::sort(keysC.begin(), keysC.end(), 
        [](const std::pair<float, SIMPLEUI_CORE::Color>& a, const std::pair<float, SIMPLEUI_CORE::Color>& b){
            return a.first < b.first;
    });
}

void sortGradientT(std::vector<std::pair<float, float>>& keysT) {
    std::sort(keysT.begin(), keysT.end(), 
        [](const std::pair<float, float>& a, const std::pair<float, float>& b){
            return a.first < b.first;
    });
}

GradientData::GradientData(std::vector<std::pair<float, SIMPLEUI_CORE::Color>> keysC) {
    sortGradientC(keysC);
    colors = keysC;   
}

GradientData::GradientData(std::vector<std::pair<float, float>> keysT) {
    sortGradientT(keysT);
    transparencies = keysT;
}

GradientData::GradientData(std::vector<std::pair<float, SIMPLEUI_CORE::Color>> keysC, std::vector<std::pair<float, float>> keysT) {
    sortGradientC(keysC);
    colors = keysC;
    sortGradientT(keysT);
    transparencies = keysT;
}

void ChangeGradientColors(int id, std::vector<std::pair<float, SIMPLEUI_CORE::Color>> keysC) {
	sortGradientC(keysC);
    
    auto it = GetCurrentContext()->gradients.find(id);
	if (it != GetCurrentContext()->gradients.end()) {
		it->second->colors = keysC;
		it->second->needUpdate = true;
	}
}

void ChangeGradientTransparencies(int id, std::vector<std::pair<float, float>> keysT) {
    sortGradientT(keysT);

	auto it = GetCurrentContext()->gradients.find(id);
	if (it != GetCurrentContext()->gradients.end()) {
		it->second->transparencies = keysT;
		it->second->needUpdate = true;
	}
}

int CreateGradient(
	const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC, 
	const std::vector<std::pair<float, float>>& keysT
) {
	
	GradientData* gr = nullptr;
	while (true) {
		auto it = GetCurrentContext()->gradients.find(GetCurrentContext()->gradientsCurrentID);
		if (it != GetCurrentContext()->gradients.end()) {
			GetCurrentContext()->gradientsCurrentID++;
		} else {
			gr = new GradientData(keysC, keysT);
			GetCurrentContext()->gradients.insert({GetCurrentContext()->gradientsCurrentID, gr});
			break;
		}
	}

	return GetCurrentContext()->gradientsCurrentID++;
}

void DestroyGradient(int id) {
	auto it = GetCurrentContext()->gradients.find(id);
	if (it != GetCurrentContext()->gradients.end()) {
		delete it->second;
		GetCurrentContext()->gradients.erase(it);
	}
}

float FloatLerp(float a, float b, float t) {
	return a + (b - a) * t;
}

void AddFontToQueue(const char* name, std::string path, int size) {
	GetCurrentContext()->queuedFonts.emplace_back(name, path, size);
}


//!////////////////////////////////////////////////////////////
//!                        TEXT PART                         //
//!////////////////////////////////////////////////////////////


bool SUI_Text::isChanged() const {
    return changed;
}

const std::string& SUI_Text::operator!() const {
    return text;
}

size_t SUI_Text::size() const {
    return text.size();
}

void SUI_Text::restate() {
    changed = false;
}

bool SUI_Text::empty() const {
    return text.empty();
}

const char* SUI_Text::c_str() const {
    return text.c_str();
}

std::string SUI_Text::substr(size_t from, size_t count) const {
    return text.substr(from, count);
}

char SUI_Text::operator[](size_t other) const {
    return text[other];
}

const SUI_Text& SUI_Text::operator=(const std::string& other) {
    if (text != other) {
        text = other;
        changed = true;
    }
    return *this;
}

const SUI_Text& SUI_Text::operator=(const char* other) {
    std::string_view st = other;

    if (text.size() != st.size()) {
        changed = true;
    } else {
        changed = changed or (text != st);
    }

    text = st;
    return *this;
}

const SUI_Text& SUI_Text::operator=(const SUI_Text& other) {
    if (text.size() != other.size()) {
        changed = true;
    } else {
        changed = changed or (text != !other);
    }

    text = !other;
    return *this;
}

void SUI_Text::operator+=(const std::string& other) {
    text += other;

    if (other.size()) {
        changed = true;
    }
}

bool SUI_Text::operator==(const std::string& other) {
    if (text.size() != other.size()) {
        return false;
    } else {
        return text == other;
    }
}

bool SUI_Text::operator==(const char* other) {
    return !strcmp(text.c_str(), other);
}

bool SUI_Text::operator!=(const char* other) {
    return strcmp(text.c_str(), other);
}

bool SUI_Text::operator!=(const std::string& other) {
    if (text.size() == other.size()) {
        return text != other;
    } else {
        return true;
    }
}

bool SUI_Text::operator==(const SUI_Text& other) {
    if (text.size() != other.size()) {
        return false;
    } else {
        return text == !other;
    }
}

SUI_Text::operator std::string() {
    return text;
}

SUI_Text::SUI_Text(const SUI_Text& other) {
    text = !other;
    changed = true;
}

SUI_Text::SUI_Text(const std::string& other) {
    text = other;
    changed = true;
}

SUI_Text::SUI_Text(const char* other) {
    text = other;
    changed = true;
}

std::vector<int> SUI_ClusterOffsets(const std::string& s) {
	std::vector<int> out;
	const utf8proc_uint8_t* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
	utf8proc_ssize_t n = static_cast<utf8proc_ssize_t>(s.size());
	utf8proc_ssize_t i = 0;
	utf8proc_int32_t prev = -1;
	utf8proc_int32_t state = 0;

	while (i < n) {
		utf8proc_int32_t cp = 0;
		utf8proc_ssize_t len = utf8proc_iterate(p + i, n - i, &cp);
		if (len < 1) { cp = 0xFFFD; len = 1; }
		if (prev < 0 or utf8proc_grapheme_break_stateful(prev, cp, &state)) {
			out.push_back(static_cast<int>(i));
		}
		prev = cp;
		i += len;
	}

	out.push_back(static_cast<int>(s.size()));
	return out;
}


//////////////////////////////////////////////////////////////
//             TASKS | ANIMATIONS | SIGNALS                 //
//////////////////////////////////////////////////////////////


Tasks::Task::Task(float TimeInSeconds, std::function<void(void)> f) : TimeLeft(TimeInSeconds), Callback(f) {
    GetCurrentContext()->ActiveTasks.push_back(this);
}

void Tasks::Task::Cancel() {
    if (TimeLeft <= 0) return;

    auto obj = find(GetCurrentContext()->ActiveTasks.begin(), GetCurrentContext()->ActiveTasks.end(), this);
    if (obj != GetCurrentContext()->ActiveTasks.end()) {
        GetCurrentContext()->ActiveTasks.erase(obj);
    }
    delete this;
}

Tasks::Task* Tasks::Task::Create(float TimeInSeconds, std::function<void(void)> f) {
    Task* t = new Task(TimeInSeconds, f);

    return t;
}

void Tasks::UpdateTasks(float dt) {
    for (int i = 0; i < GetCurrentContext()->ActiveTasks.size();) {
        if (GetCurrentContext()->ActiveTasks[i]->TimeLeft <= 0) {
            Task* t = GetCurrentContext()->ActiveTasks[i];
            GetCurrentContext()->ActiveTasks.erase(GetCurrentContext()->ActiveTasks.begin() + i);

            t->Callback();
            delete t;
        } else {
            GetCurrentContext()->ActiveTasks[i]->TimeLeft -= dt;
            i++;
        }
    }
}

void IChangedSignal::Disconnect() {
	if (deleted) return;
	deleted = true;
	GetCurrentContext()->SignalsToDelete.push_back(this);
}

inline float Animate::GetTime(Function f, Ease e, float t) {
    t = std::clamp(t, 0.0f, 1.0f);

    if (f == Linear) { return t; }

    if (f == Quad) {
        if (e == In) { return t * t; } else { float a = 1.0f - t; return 1.0f - a * a; }
    }

    if (f == Cube) {
        if (e == In) { return t * t * t; } else { float a = 1.0f - t; return 1.0f - a * a * a; }
    }

    if (f == Exponential) {
        const float k = 3.0f;

        if (e == In) {
            return (expf(k * t) - 1.0f) / (expf(k) - 1.0f);
        } else {
            return 1.0f - (expf(k * (1.0f - t)) - 1.0f) / (expf(k) - 1.0f);
        }
    }

    if (f == Sine) {
        if (e == In) { return 1.0f - cosf((PI * t) / 2.0f); } else { return sinf((PI * t) / 2.0f); }
    }

    if (f == Circular) {
        if (e == In) { return 1.0f - sqrtf(1.0f - t * t); } else { float a = t - 1.0f; return sqrtf(1.0f - a * a); }
    }

    if (f == Bounce) {
        auto bounceOut = [](float x) -> float {
            const float n1 = 7.5625f;
            const float d1 = 2.75f;

            if (x < 1.0f / d1) return n1 * x * x;
            else if (x < 2.0f / d1) { x -= 1.5f / d1; return n1 * x * x + 0.75f; } else if (x < 2.5f / d1) { x -= 2.25f / d1; return n1 * x * x + 0.9375f; } else { x -= 2.625f / d1; return n1 * x * x + 0.984375f; }
        };

        if (e == In) {
            return 1.0f - bounceOut(1.0f - t);
        } else {
            return bounceOut(t);
        }
    }

    return t;
}

Animate::Animation::Animation(int* ptr, float time, int endValue, Animate::AnimationType type, Function func, Ease ease) : type(type), startValueI(*ptr), endValueI(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::Animation::Animation(float* ptr, float time, float endValue, Animate::AnimationType type, Function func, Ease ease) : type(type), startValueF(*ptr), endValueF(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::Animation::Animation(SIMPLEUI_CORE::Color* ptr, float time, SIMPLEUI_CORE::Color endValue, Animate::AnimationType type, Function func, Ease ease) : type(type), startValueC(*ptr), endValueC(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::Animation::Animation(SpecialVector2* ptr, float time, SpecialVector2 endValue, Animate::AnimationType type, Function func, Ease ease) : type(type), startValueV(*ptr), endValueV(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::Animation::Animation(SpecialVector2::num_x* ptr, float time, float endValue, Animate::AnimationType type, Function func, Ease ease) : type(type), startValueNX(*ptr), endValueNX(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::Animation::Animation(SpecialVector2::num_y* ptr, float time, float endValue, Animate::AnimationType type, Function func, Ease ease) : type(type), startValueNY(*ptr), endValueNY(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}

#define ANIMATE_UPDATE_IMPLEMENTATION currentTime += GetCurrentContext()->DeltaTime; \
    if (currentTime >= endTime) { \
        if (type == AnimationType::INT) { *(int*)ptr = endValueI; } \
        else if (type == AnimationType::FLOAT) { *(float*)ptr = endValueF; } \
        else if (type == AnimationType::COLOR) { *(SIMPLEUI_CORE::Color*)ptr = endValueC; } \
        else if (type == AnimationType::VECTOR2) { *(SpecialVector2*)ptr = endValueV; } \
        else if (type == AnimationType::NUMX) { *(SpecialVector2::num_x*)ptr = endValueNX; } \
        else if (type == AnimationType::NUMY) { *(SpecialVector2::num_y*)ptr = endValueNY; } \
        return true; \
    } \
    if (type == AnimationType::INT) { *(int*)ptr = FloatLerp(startValueI, endValueI, GetTime(func, ease, currentTime / endTime)); } \
    else if (type == AnimationType::FLOAT) { *(float*)ptr = FloatLerp(startValueF, endValueF, GetTime(func, ease, currentTime / endTime)); } \
    else if (type == AnimationType::COLOR) { *(SIMPLEUI_CORE::Color*)ptr = ColorLerp(startValueC, endValueC, GetTime(func, ease, currentTime / endTime)); } \
    else if (type == AnimationType::VECTOR2) { *(SpecialVector2*)ptr = SpecialVector2{ FloatLerp(startValueV.x, endValueV.x, GetTime(func, ease, currentTime / endTime)), FloatLerp(startValueV.y, endValueV.y, GetTime(func, ease, currentTime / endTime)) }; } \
    else if (type == AnimationType::NUMX) { *(SpecialVector2::num_x*)ptr = FloatLerp(startValueNX, endValueNX, GetTime(func, ease, currentTime / endTime)); } \
    else if (type == AnimationType::NUMY) { *(SpecialVector2::num_y*)ptr = FloatLerp(startValueNY, endValueNY, GetTime(func, ease, currentTime / endTime)); } \
    return false;

bool Animate::Animation::Update() {
    ANIMATE_UPDATE_IMPLEMENTATION
}

bool Animate::SafeAnimation::Update() {
    ANIMATE_UPDATE_IMPLEMENTATION
}

Animate::SafeAnimation::SafeAnimation(Instance* l, int* ptr, float time, int endValue, Animate::AnimationType type, Function func, Ease ease) : LinkedTo(l), type(type), startValueI(*ptr), endValueI(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::SafeAnimation::SafeAnimation(Instance* l, float* ptr, float time, float endValue, Animate::AnimationType type, Function func, Ease ease) : LinkedTo(l), type(type), startValueF(*ptr), endValueF(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::SafeAnimation::SafeAnimation(Instance* l, SIMPLEUI_CORE::Color* ptr, float time, SIMPLEUI_CORE::Color endValue, Animate::AnimationType type, Function func, Ease ease) : LinkedTo(l), type(type), startValueC(*ptr), endValueC(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::SafeAnimation::SafeAnimation(Instance* l, SpecialVector2* ptr, float time, SpecialVector2 endValue, Animate::AnimationType type, Function func, Ease ease) : LinkedTo(l), type(type), startValueV(*ptr), endValueV(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::SafeAnimation::SafeAnimation(Instance* l, SpecialVector2::num_x* ptr, float time, float endValue, Animate::AnimationType type, Function func, Ease ease) : LinkedTo(l), type(type), startValueNX(*ptr), endValueNX(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
Animate::SafeAnimation::SafeAnimation(Instance* l, SpecialVector2::num_y* ptr, float time, float endValue, Animate::AnimationType type, Function func, Ease ease) : LinkedTo(l), type(type), startValueNY(*ptr), endValueNY(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}

void Animate::StopAnimation(void* ptr) {
    auto an = GetCurrentContext()->ActiveAnimations.find(ptr);
    if (an != GetCurrentContext()->ActiveAnimations.end()) {
        delete an->second;
        GetCurrentContext()->ActiveAnimations.erase(an);
    }

    auto an2 = GetCurrentContext()->ActiveSafeAnimations.find(ptr);
    if (an2 != GetCurrentContext()->ActiveSafeAnimations.end()) {

        SafeAnimation* animation = an2->second;

        auto it = GetCurrentContext()->ActiveSafeAnimationsLinks.find(const_cast<Instance*>(animation->LinkedTo));
        if (it != GetCurrentContext()->ActiveSafeAnimationsLinks.end()) {
            for (int i = 0; i < it->second.size(); i++) {
                if (it->second[i] == ptr) {
                    it->second.erase(it->second.begin() + i);
                    break;
                }
            }
        }

        delete animation;
        GetCurrentContext()->ActiveSafeAnimations.erase(an2);
    }
}

template <class T, class LerpFn>
std::vector<std::pair<float, T>> ResampleStops(const std::vector<std::pair<float, T>>& s,
std::size_t n, LerpFn lerp) {
    std::vector<std::pair<float, T>> out; out.reserve(n);
    const std::size_t last = s.size() - 1;

    for (std::size_t i = 0; i < n; i++) {
        float f = n > 1 ? static_cast<float>(i) * static_cast<float>(last) / static_cast<float>(n - 1) : 0.0f;
        std::size_t lo = std::min(static_cast<std::size_t>(f), last);
        std::size_t hi = std::min(lo + 1, last);
        float k = f - static_cast<float>(lo);
        out.emplace_back(FloatLerp(s[lo].first, s[hi].first, k), lerp(s[lo].second, s[hi].second, k));
    }

    return out;
}

template <class T, class LerpFn>
std::vector<std::pair<float, T>> LerpStops(const std::vector<std::pair<float, T>>& a,
const std::vector<std::pair<float, T>>& b, float t, LerpFn lerp) {
    if (b.empty()) return {};
    if (a.empty()) return b;

    auto ra = ResampleStops(a, b.size(), lerp);
    std::vector<std::pair<float, T>> out; out.reserve(b.size());

    for (std::size_t i = 0; i < b.size(); i++) {
        out.emplace_back(FloatLerp(ra[i].first, b[i].first, t), lerp(ra[i].second, b[i].second, t));
    }

    return out;
}

std::vector<std::pair<float, float>> TransparenciesVectorsLerp(const std::vector<std::pair<float, float>>& a, const std::vector<std::pair<float, float>>& b, float t) {
    return LerpStops(a, b, t, FloatLerp);
}

std::vector<std::pair<float, SIMPLEUI_CORE::Color>> ColorsVectorsLerp(const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& a, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& b, float t) {
    return LerpStops(a, b, t, SIMPLEUI_CORE::ColorLerp);
}

bool Animate::Gradients::GradientAnimationData::Update() {
    auto it = GetCurrentContext()->gradients.find(id);
    if (it == GetCurrentContext()->gradients.end()) return true;
    currentTime+=GetCurrentContext()->DeltaTime;

    bool r = false;
    float t = GetTime(func, ease, currentTime / endTime);

    if (currentTime >= endTime) {
        r = true;
        t = GetTime(func, ease, 1);
    }

    GradientData* g = it->second;
    if (endT.size()) {
        g->transparencies = TransparenciesVectorsLerp(startT, endT, t);
        g->needUpdate = true;
    }

    if (endC.size()) {
        g->colors = ColorsVectorsLerp(startC, endC, t);
        g->needUpdate = true;
    }

    return r;
}

void Animate::Gradients::StopAnimation(int gradientID) {
    auto it = GetCurrentContext()->ActiveGradientAnimations.find(gradientID);
    if (it != GetCurrentContext()->ActiveGradientAnimations.end()) {
        GetCurrentContext()->ActiveGradientAnimations.erase(it);
    }
}

void Animate::Gradients::Create(int gradientID, float seconds, const std::vector<std::pair<float, float>>& keysT, Function func, Ease ease) {
    StopAnimation(gradientID);

    if (keysT.empty()) return;

    auto it = GetCurrentContext()->gradients.find(gradientID);
    if (it == GetCurrentContext()->gradients.end()) {
        return;
    }

    GradientAnimationData data;
    data.id = gradientID;
    data.endTime = seconds;
    data.endT = keysT;
    data.startT = it->second->transparencies;

    sortGradientT(data.endT);

    GetCurrentContext()->ActiveGradientAnimations.insert({data.id, std::move(data)});
}

void Animate::Gradients::Create(int gradientID, float seconds, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC, Function func, Ease ease) {
    StopAnimation(gradientID);

    if (keysC.empty()) return;

    auto it = GetCurrentContext()->gradients.find(gradientID);
    if (it == GetCurrentContext()->gradients.end()) {
        return;
    }

    GradientAnimationData data;
    data.id = gradientID;
    data.endTime = seconds;
    data.endC = keysC;
    data.startC = it->second->colors;

    sortGradientC(data.endC);

    GetCurrentContext()->ActiveGradientAnimations.insert({data.id, std::move(data)});
}

void Animate::Gradients::Create(int gradientID, float seconds, const std::vector<std::pair<float, float>>& keysT, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC, Function func, Ease ease) {
     StopAnimation(gradientID);

    if (keysT.empty() and keysC.empty()) return;

    auto it = GetCurrentContext()->gradients.find(gradientID);
    if (it == GetCurrentContext()->gradients.end()) {
        return;
    }

    GradientAnimationData data;
    data.id = gradientID;
    data.endTime = seconds;
    if (keysC.size()) data.endC = keysC;
    if (keysT.size()) data.endT = keysT;
    if (keysC.size()) data.startC = it->second->colors;
    if (keysT.size()) data.startT = it->second->transparencies;

    sortGradientC(data.endC);
    sortGradientT(data.endT);

    GetCurrentContext()->ActiveGradientAnimations.insert({data.id, std::move(data)});
}

void Animate::UpdateAnimations(float t) {
    std::vector<Animation*> doneA;
    for (auto it = GetCurrentContext()->ActiveAnimations.begin(); it != GetCurrentContext()->ActiveAnimations.end();) {
        if (it->second->Update()) {
            doneA.push_back(it->second);
            it = GetCurrentContext()->ActiveAnimations.erase(it);
        } else {
            it++;
        }
    }

    std::vector<std::pair<void*, SafeAnimation*>> doneS;
    for (auto it = GetCurrentContext()->ActiveSafeAnimations.begin(); it != GetCurrentContext()->ActiveSafeAnimations.end();) {
        if (it->second->Update()) {
            doneS.emplace_back(it->first, it->second);
            it = GetCurrentContext()->ActiveSafeAnimations.erase(it);
        } else {
            it++;
        }
    }

    for (auto& [key, sa] : doneS) {
        auto link = GetCurrentContext()->ActiveSafeAnimationsLinks.find(const_cast<Instance*>(sa->LinkedTo));
        if (link != GetCurrentContext()->ActiveSafeAnimationsLinks.end()) {
            auto& v = link->second;
            v.erase(std::remove(v.begin(), v.end(), key), v.end());
        }
    }

    for (Animation* a : doneA) {
        a->Completed();
        delete a;
    }
    for (auto& [key, sa] : doneS) {
        sa->Completed();
        delete sa;
    }


    for (auto it = GetCurrentContext()->ActiveGradientAnimations.begin(); it != GetCurrentContext()->ActiveGradientAnimations.end();) {
        if (it->second.Update()) {
            it = GetCurrentContext()->ActiveGradientAnimations.erase(it);
        } else {
            it++;
        }
    }
}

//!////////////////////////////////////////////////////////////
//!                  ADDITIONAL CLASSES PART                 //
//!////////////////////////////////////////////////////////////

SpecialVector2::SpecialVector2(float x_val, float y_val, Object2D* parental) : parentalObj(parental), x(x_val), y(y_val) {}
SpecialVector2::SpecialVector2(const SIMPLEUI_CORE::Vector2& other) : x(other.x), y(other.y) {}
SpecialVector2::SpecialVector2(const SpecialVector2& other) : x(other.x.n), y(other.y.n) {}

SpecialVector2::operator SIMPLEUI_CORE::Vector2() const {
    return { x.n, y.n };
}

SpecialVector2& SpecialVector2::operator=(const SpecialVector2& other) {
    if (alarmWhenChanged and (x.n != other.x.n or y.n != other.y.n)) {
        alarmWhenChanged = false;
        x = other.x;
        y = other.y;
        alarmWhenChanged = true;

        if (parentalObj) {
            UpdateObject2DVector(parentalObj);
        }
    } else {
        x.n = other.x.n;
        y.n = other.y.n;
    }

    return *this;
}

bool SpecialVector2::operator==(const SpecialVector2& other) const {
    return other.x.n == x.n and other.y.n == y.n;
}



void InstanceCallback::operator()(Instance* a, Instance* b) const {
    if (func) {
        func(a, b);
    }
}



Instance* ParentInstance::operator->() const {
    return Parent;
}

bool ParentInstance::operator==(std::nullptr_t) const { 
    return Parent == nullptr; 
}

bool ParentInstance::operator!=(std::nullptr_t) const { 
    return Parent != nullptr; 
}

ParentInstance::operator bool() const {
    return Parent != nullptr;
}

void ParentInstance::SetDirectly(Instance* ptr) {
	Parent = ptr;
}

void ParentInstance::operator=(Instance* ptr) {
	if (This) {
		This->SetParent(ptr);
	}
}

void ParentInstance::operator=(const ParentInstance& o) { 
    *this = static_cast<Instance*>(o.Parent); 
}

ParentInstance::ParentInstance(Instance* t) : This(t) {}




void ChildrenInstance::clear() {
    Children.clear();
}

void ChildrenInstance::erase(std::vector<Instance*>::const_iterator it) {
    Children.erase(it);
}

void ChildrenInstance::push_back(Instance* obj) {
    Children.push_back(obj);
}

ChildrenInstance::iterator ChildrenInstance::mbegin() { 
    return Children.begin(); 
}

ChildrenInstance::iterator ChildrenInstance::mend() { 
    return Children.end(); 
}

ChildrenInstance::ChildrenInstance(const ChildrenInstance& o) {
    Children = o.Children;
}

ChildrenInstance::const_iterator ChildrenInstance::begin() const { 
    return Children.cbegin(); 
}

ChildrenInstance::const_iterator ChildrenInstance::end() const { 
    return Children.cend(); 
}

ChildrenInstance::const_reverse_iterator ChildrenInstance::rbegin() const { 
    return Children.crbegin(); 
}

ChildrenInstance::const_reverse_iterator ChildrenInstance::rend() const { 
    return Children.crend(); 
}

size_t ChildrenInstance::size() const {
    return Children.size();
}

size_t ChildrenInstance::capacity() const {
    return Children.capacity();
}

bool ChildrenInstance::empty() const {
    return Children.empty();
}

Instance* const ChildrenInstance::back() const {
    return Children.back();
}

Instance* const ChildrenInstance::front() const {
    return Children.front();
}

Instance* ChildrenInstance::operator[](size_t index) const {
    assert(index < Children.size() and "operator[] out of bounds in children");
    return Children[index];
}

Instance* ChildrenInstance::at(size_t index) const {
    assert(index < Children.size() and "operator[] out of bounds in children");
    return Children[index];
}

const std::vector<Instance*>* ChildrenInstance::operator->() const {
    return &Children;
}

//!////////////////////////////////////////////////////////////
//!                  INSTANCE PART                           //
//!////////////////////////////////////////////////////////////

void Instance::SameUpdate() {
    childrenAddedInFrame.clear();
    childrenRemovedInFrame.clear();
}

void Instance::BasicCloneOperation(Instance* copyfrom) {
    this->Parent.This = this;
    this->Parent.SetDirectly(nullptr);
    this->Children.clear();

    lastUpdateFrame = GetCurrentContext()->framesSinceStart - 1;

    updateWhenWillBeVisible = true;
    GetCurrentContext()->sceneDirty = true;
    
    if (GetCurrentContext()->freeIDs.empty()) {
        this->UniqueID = GetCurrentContext()->currentUniqueObjectID++;
        GetCurrentContext()->deletedObjectsByID.push_back(0);
    } else {
        this->UniqueID = GetCurrentContext()->freeIDs.back();
        GetCurrentContext()->freeIDs.pop_back();
        GetCurrentContext()->deletedObjectsByID[this->UniqueID] = 0;
    }
    
    if (!copyfrom) return;

    for (Instance* c : copyfrom->Children) {
        c->Clone()->SetParent(this);
    }
}

Instance::Instance(bool a) : __ParentObject(true) {
    if (GetCurrentContext()->freeIDs.empty()) {
        this->UniqueID = GetCurrentContext()->currentUniqueObjectID++;
        GetCurrentContext()->deletedObjectsByID.push_back(0);
    } else {
        this->UniqueID = GetCurrentContext()->freeIDs.back();
        GetCurrentContext()->freeIDs.pop_back();
        GetCurrentContext()->deletedObjectsByID[this->UniqueID] = 0;
    }
}

bool Instance::HasEvent(EventType t) const {
    for (auto& [id, type, _, __] : events) {
        if (type == t) {
            return true;
        }
    }
    return false;
}

Instance* Instance::FindChild(const std::string& name) const {
    for (auto obj : Children) {
        if (obj->Name == name) {
            return obj;
        }
    }
    return nullptr;
}

Instance* Instance::FindChildOfClass(InstanceType cls) {
    for (Instance* obj : Children) {
        if (obj->Class == cls) {
            return obj;
        }
    }
    return nullptr;
}

bool Instance::IsAncestorOf(Instance* other) const {
    Instance* ptr = other;
    while (ptr->Parent != nullptr and !ptr->__ParentObject) {
        if (ptr->Parent == this) return true;
        ptr = ptr->Parent;
    }
    return false;
}

Instance* Instance::FindFirstAncestorOfClass(InstanceType cls) {
    Instance* ptr = this;
    while (ptr->Parent != nullptr and !ptr->__ParentObject) {
        if (ptr->Parent->Class == cls) return ptr->Parent;
        ptr = ptr->Parent;
    }
    return nullptr;
}

Instance* Instance::FindFirstDescendantOfClass(InstanceType cls) {
    std::function<Instance* (Instance*)> l = [&](Instance* ptr) -> Instance* {
        for (Instance* child : ptr->Children) {
            if (child->Class == cls) {
                return child;
            }
            Instance* res = l(child);
            if (res) {
                return res;
            }
        }
        return nullptr;
    };
    return l(this);
}

Instance* Instance::FindFirstDescendant(const std::string& name) {
    std::function<Instance* (Instance*)> l = [&](Instance* ptr) -> Instance* {
        for (Instance* child : ptr->Children) {
            if (child->Name == name) {
                return child;
            }
            Instance* res = l(child);
            if (res) {
                return res;
            }
        }
        return nullptr;
    };
    return l(this);
}

std::vector<Instance*> Instance::GetDescendants(const std::function<bool(Instance*)>& condition) {
    std::vector<Instance*> out;
    std::function<void(Instance*)> l = [&](Instance* ptr) {
        for (Instance* child : ptr->Children) {
            if (condition(child)) {
                out.push_back(child);
            }
            l(child);
        }
    };
    l(this);
    return out;
}

bool Instance::IsDescendantOf(Instance* maybeAncestor) const {
    const Instance* ptr = this;
    while (ptr->Parent != nullptr and !ptr->__ParentObject) {
        if (ptr->Parent == maybeAncestor) return true;
        ptr = ptr->Parent;
    }
    return false;
}

void Instance::EventHandler() {
    if (events.empty()) return;

    for (const auto& [id, type, func, _] : events) {
        if (type == TICK) {
            func(this);
        } else if (type == CHILD_ADDED) {
            for (auto& [id, ptr] : childrenAddedInFrame) {
                func(this, (GetCurrentContext()->deletedObjectsByID[id] ? nullptr : ptr));
            }
        } else if (type == CHILD_REMOVED) {
            for (auto& [id, ptr] : childrenRemovedInFrame) {
                func(this, (GetCurrentContext()->deletedObjectsByID[id] ? nullptr : ptr));
            }
        }
    }
}

void Instance::SetSizePosUpdateFlag() {
    updateWhenWillBeVisible = true;
}

void Instance::Update(bool posOrSizeChanged) {
    if (lastUpdateFrame == GetCurrentContext()->framesSinceStart) return;
    lastUpdateFrame = GetCurrentContext()->framesSinceStart;

    SameUpdate();

    if (updateChildrenZIndex) {
        UpdateChildren(this);
    }

    EventHandler();
    if (GetCurrentContext()->deletedObjectsByID[UniqueID]) return;

    for (int i = 0; i < Children.size(); i++) {
        Instance* child = Children[i];
        child->Update(posOrSizeChanged or updateWhenWillBeVisible);
    }

    updateWhenWillBeVisible = false;
}

Instance* Instance::New(Instance* parent) {
    Instance* i = new Instance(parent);
    return i;
}

void Instance::Destroy() {
    Delete(this);
}

Instance* Instance::Clone() const {
    Instance* i = new Instance(*this);
    i->BasicCloneOperation(const_cast<Instance*>(this));
    return i;
}

void Instance::DeleteAllChildren() {
	if (!DontSeekParent and Parent) {
		Instance* scrollChild = (this->Parent->Class == SCROLLFRAME ? this : GetAncestorWhichParentIsScrollFrame(this));

		if (scrollChild) {
			static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
		}
	}

	for (int i = 0; i < Children.size(); i++) {
		Instance* c = Children[i];
		if (!c->DestroyCalled) c->DontSeekParent = true;
		childrenRemovedInFrame.push_back({ c->UniqueID, c });
		Delete(c);
	}

	Children.clear();

	if (Class == SCROLLFRAME) {
		for (auto& [c1, layer] : static_cast<ScrollFrame*>(this)->Grid) {
			for (auto& [c2, sec] : layer) {
				delete sec;
			}
		}

		static_cast<ScrollFrame*>(this)->Grid.clear();
		static_cast<ScrollFrame*>(this)->SectorsOnObject.clear();
		static_cast<ScrollFrame*>(this)->Tick.clear();
		static_cast<ScrollFrame*>(this)->isTick.clear();
		static_cast<ScrollFrame*>(this)->sectorsOnView.clear();
		static_cast<ScrollFrame*>(this)->toUpdateSectors.clear();
	}
}

Instance::Instance(Instance* p) : Parent(this) {
	GetCurrentContext()->sceneDirty = true;

	if (GetCurrentContext()->freeIDs.empty()) {
        this->UniqueID = GetCurrentContext()->currentUniqueObjectID++;
        GetCurrentContext()->deletedObjectsByID.push_back(0);
    } else {
        this->UniqueID = GetCurrentContext()->freeIDs.back();
        GetCurrentContext()->freeIDs.pop_back();
        GetCurrentContext()->deletedObjectsByID[this->UniqueID] = 0;
    }

	Parent = p;
}

size_t Instance::AddEvent(EventType t, InstanceCallback f, SIMPLEUI_CORE::MouseButton m) {
	GetCurrentContext()->EventToAdd.push_back({this, currentEventID, t, f, m});
	return currentEventID++;
}

void Instance::RemoveEvent(size_t id) {
	GetCurrentContext()->EventToRemove.push_back({this, id});
}

void Instance::SetParent(Instance* ptr) {
	if (ptr == this or ptr == Parent) return;
	if (ptr and (DestroyCalled or ptr->DestroyCalled)) return;
	for (Instance* p = ptr; p; p = p->Parent) {
		if (p == this) return;
	}

	GetCurrentContext()->changedParentThisFrame = true;
	GetCurrentContext()->sceneDirty = true;

	if (Parent and !DontSeekParent) {
		Instance* scrollChild = (Parent->Class == SCROLLFRAME ? this : GetAncestorWhichParentIsScrollFrame(this));

		if (scrollChild) {
			static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
		}

		for (int i = 0; i < Parent->Children.size(); i++) {
			if (Parent->Children[i] == this) {
				Parent->Children.erase(Parent->Children.begin() + i);
				break;
			}
		}

		Parent->childrenRemovedInFrame.push_back({UniqueID, this});
	}

	Parent.SetDirectly(ptr);

	if (ptr) {
		ptr->Children.push_back(this);
		ptr->childrenAddedInFrame.push_back({UniqueID, this});
		ptr->updateChildrenZIndex = true;

		Instance* scrollChild = (Parent->Class == SCROLLFRAME ? this : GetAncestorWhichParentIsScrollFrame(this));

		if (scrollChild) {
			static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
		}
	}
}

Instance* GetRoot() {
	if (!GetCurrentContext()->root) {
		GetCurrentContext()->root = Instance::New(nullptr);
		GetCurrentContext()->root->Name = "Root";
	}
	return GetCurrentContext()->root;
}

Instance* GetAncestorWhichParentIsScrollFrame(Instance* ptr) {
	if (!GetCurrentContext()->changedParentThisFrame) return ptr->AncestorScrollFrame;

	while (ptr->Parent != nullptr) {
		if (ptr->Parent->Class == SCROLLFRAME) {
			ptr->AncestorScrollFrame = ptr;
			return ptr;
		}
		ptr = ptr->Parent;
	}

	ptr->AncestorScrollFrame = nullptr;

	return nullptr;
}

bool Is2DInheritor(InstanceType type) {
	if (type == INSTANCE or
		type == LINEEX or
		type == STRING_VALUE or
		type == BOOL_VALUE or
		type == VECTOR2_VALUE or
		type == INT_VALUE or
		type == FLOAT_VALUE or
		type == OBJECT_VALUE or
		type == ADDRESS_VALUE or
		type == COLOR_VALUE or
		type == FOLDER
		) {
		return false;
	}

	return true;
}

bool Is2DInheritor(Instance* obj) {
	return Is2DInheritor(obj->Class);
}

void UpdateChildren(Instance* parent) {
	if (!parent) return;
	parent->updateChildrenZIndex = false;
	std::stable_sort(parent->Children.mbegin(), parent->Children.mend(), [](Instance* a, Instance* b) {
		int zA = 0;
		int zB = 0;

		if (Is2DInheritor(a->Class)) {
			zA = static_cast<Object2D*>(a)->ZIndex;
		}

		if (Is2DInheritor(b->Class)) {
			zB = static_cast<Object2D*>(b)->ZIndex;
		}

		return zA < zB;
	});
}

//!////////////////////////////////////////////////////////////
//!                  DRAWING PART                            //
//!////////////////////////////////////////////////////////////

void RectGPU::Init() {
    float corners[8] = { 0, 0, 0, 1, 1, 1, 1, 0 };
    unsigned short idx[6] = { 0, 1, 3, 1, 2, 3 };

    #ifndef GLES30
        glCreateVertexArrays(1, &vao);

        glCreateBuffers(1, &cornersVbo);
        glNamedBufferStorage(cornersVbo, sizeof(corners), corners, 0);

        glCreateBuffers(1, &ebo);
        glNamedBufferStorage(ebo, sizeof(idx), idx, 0);

        glCreateBuffers(1, &vbo);
        glNamedBufferStorage(vbo, (GLsizeiptr)RingCapacity * sizeof(RectInstance), nullptr, GL_DYNAMIC_STORAGE_BIT);

        glCreateBuffers(1, &clipSsbo);

        glVertexArrayVertexBuffer(vao, 0, cornersVbo, 0, 2 * sizeof(float));
        glVertexArrayVertexBuffer(vao, 1, vbo, 0, sizeof(RectInstance));
        glVertexArrayElementBuffer(vao, ebo);

        glEnableVertexArrayAttrib(vao, 0);
        glVertexArrayAttribFormat(vao, 0, 2, GL_FLOAT, GL_FALSE, 0);
        glVertexArrayAttribBinding(vao, 0, 0);

        struct Attr { GLuint loc; GLint size; GLenum type; GLboolean norm; GLuint offset; };
        const Attr attrs[] = {
            { 6, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, x) },
            { 7, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, ox) },
            { 8, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, dx) },
            { 9, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, u0) },
            { 10, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, r) },
            { 11, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, br) },
            { 12, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, inset) },
            { 13, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, clip) },
            { 14, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, shape) },
            { 1, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gu0) },
            { 2, 2, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gradRot) },
        };
        for (const Attr& a : attrs) {
            glEnableVertexArrayAttrib(vao, a.loc);
            glVertexArrayAttribFormat(vao, a.loc, a.size, a.type, a.norm, a.offset);
            glVertexArrayAttribBinding(vao, a.loc, 1);
        }
        glVertexArrayBindingDivisor(vao, 1, 1);
    #else
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &cornersVbo);
        glBindBuffer(GL_ARRAY_BUFFER, cornersVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (const void*)0);

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)RingCapacity * sizeof(RectInstance), nullptr, GL_DYNAMIC_DRAW);

        struct Attr { GLuint loc; GLint size; GLenum type; GLboolean norm; GLuint offset; };
        const Attr attrs[] = {
            { 6, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, x) },
            { 7, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, ox) },
            { 8, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, dx) },
            { 9, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, u0) },
            { 10, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, r) },
            { 11, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, br) },
            { 12, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, inset) },
            { 13, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, clip) },
            { 14, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, shape) },
            { 1, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gu0) },
            { 2, 2, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gradRot) },
        };
        for (const Attr& a : attrs) {
            glEnableVertexAttribArray(a.loc);
            glVertexAttribPointer(a.loc, a.size, a.type, a.norm, sizeof(RectInstance), (const void*)(uintptr_t)a.offset);
            glVertexAttribDivisor(a.loc, 1);
        }

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

        glGenTextures(1, &clipTex);
        glBindTexture(GL_TEXTURE_2D, clipTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
    #endif
}

void RectGPU::UploadClips(const void* data, size_t bytes) {
    if (bytes == 0) return;
    #ifndef GLES30
        if (bytes > clipSsboCapacity) {
            clipSsboCapacity = std::max(bytes, clipSsboCapacity * 2);
            glNamedBufferData(clipSsbo, (GLsizeiptr)clipSsboCapacity, nullptr, GL_DYNAMIC_DRAW);
        }
        glNamedBufferSubData(clipSsbo, 0, (GLsizeiptr)bytes, data);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, clipSsbo);
    #else
        int vec4Count = (int)(bytes / (4 * sizeof(float)));
        int rows = (vec4Count + 1023) / 1024;

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, clipTex);

        if (rows > clipTexHeight) {
            clipTexHeight = std::max(rows, clipTexHeight * 2);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 1024, clipTexHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
        }

        int fullRows = vec4Count / 1024;
        int rem = vec4Count & 1023;
        const float* ptr = (const float*)data;

        if (fullRows > 0) {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1024, fullRows, GL_RGBA, GL_FLOAT, ptr);
        }
        if (rem > 0) {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, fullRows, rem, 1, GL_RGBA, GL_FLOAT, ptr + fullRows * 1024 * 4);
        }
    #endif
}

SIMPLEUI_CORE::Matrix RectGPU::Mul(const SIMPLEUI_CORE::Matrix& l, const SIMPLEUI_CORE::Matrix& r) {
    SIMPLEUI_CORE::Matrix out;
    const float* a = &l.m0;
    const float* b = &r.m0;
    float* o = &out.m0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            o[4 * i + j] = a[4 * i] * b[j] + a[4 * i + 1] * b[4 + j] + a[4 * i + 2] * b[8 + j] + a[4 * i + 3] * b[12 + j];
        }
    }
    return out;
}

void RectGPU::PushInstance(SIMPLEUI_CORE::Vector2 pos, SIMPLEUI_CORE::Vector2 size, 
    float roundness, float thickness, float inset, SIMPLEUI_CORE::Color fill, 
    SIMPLEUI_CORE::Color border, float rotation, SIMPLEUI_CORE::Vector2 origin, 
    const RectGPU::QuadTex& t, float clip, float shape, const RectGPU::QuadTex& grad, 
    float gradRotation) {

    float z = floorf(thickness) + std::clamp(roundness, 0.0f, 1.0f) * 0.99f;
    float dw = t.use > 0.5f ? t.dest.width : 0.0f;
    GetCurrentContext()->insts.emplace_back(
        pos.x, pos.y, size.x, size.y,
        origin.x, origin.y, rotation * DEG2RAD, z,
        t.dest.x, t.dest.y, dw, t.dest.height,
        t.u0, t.v0, t.u1, t.v1,
        fill.r, fill.g, fill.b, fill.a,
        border.r, border.g, border.b, border.a,
        inset,
        clip,
        shape,
        grad.u0, grad.v0, grad.u1, grad.v1,
        gradRotation * DEG2RAD,
        grad.use > 0.5f ? 1.0f : 0.0f
    );
}

void RectGPU::Invalidate() {
    vao = 0;
    cornersVbo = 0;
    vbo = 0;
    ebo = 0;
    vboCursor = 0;
    gradientAtlasId = 0;
    #ifndef GLES30
        clipSsbo = 0;
        clipSsboCapacity = 0;
    #else
        clipTex = 0;
        clipTexHeight = 0;
    #endif
}

void RectGPU::Release() {
    if (vao) glDeleteVertexArrays(1, &vao);
    #ifndef GLES30
        GLuint bufs[] = { cornersVbo, vbo, ebo, clipSsbo };
    #else
        GLuint bufs[] = { cornersVbo, vbo, ebo };
        if (clipTex) glDeleteTextures(1, &clipTex);
    #endif
    for (GLuint b : bufs) if (b) glDeleteBuffers(1, &b);
    GetCurrentContext()->insts.clear();
    Invalidate();
}

void DrawRoundRectBatch(const RoundRectData& r) {
    GetCurrentContext()->currentCustomShader = GetCurrentContext()->rectangleRoundnessShader;
    if (r.Texture.id) {
        auto& cur = GetCurrentContext()->currentBatchTexture;
        if (cur and cur != r.Texture.id) FlushRectanglesBatch();
        cur = r.Texture.id;
    }

    RectGPU::QuadTex qt{};
    if (r.Texture.id) {
        SIMPLEUI_CORE::Rectangle s = r.Source;
        if (s.width < 0) s.x -= s.width;
        if (s.height < 0) s.y -= s.height;
        float tw = (float)r.Texture.width;
        float th = (float)r.Texture.height;
        qt.dest = r.Destination;
        qt.u0 = s.x / tw;
        qt.v0 = s.y / th;
        qt.u1 = (s.x + s.width) / tw;
        qt.v1 = (s.y + s.height) / th;
        qt.use = 1.0f;
    }

    unsigned char fillA = (unsigned char)(r.Color.a * (1 - r.Transparency));
    unsigned char borderA = (unsigned char)(r.BorderColor.a * (1 - r.BorderTransparency));
    bool hasBorder = r.BorderThickness > 0 and borderA;
    if (!fillA and !hasBorder) return;

    float off = 0.0f;
    if (hasBorder) {
        float k = (r.borderType == BorderPlacement::BORDER_INNER) ? 0.0f : ((r.borderType == BorderPlacement::BORDER_MIDDLE) ? 0.5f : 1.0f);
        off = std::roundf(r.BorderThickness * k);
    }

    RectGPU::QuadTex gq{};
    if (r.GradientIndex != -1) {
        auto it = GetCurrentContext()->gradients.find(r.GradientIndex);
        if (it != GetCurrentContext()->gradients.end()) {
            const AtlasTexture& g = it->second->Texture();
            if (g.id) {
				GLuint atlasId = g.currentAtlas->texture().id;
				auto& curG = GetCurrentContext()->currentBatchGradientAtlas;
				if (curG and curG != atlasId) FlushRectanglesBatch();
				curG = atlasId;
				RectGPU::gradientAtlasId = atlasId;

                float aw = (float)g.currentAtlas->texture().width;
                float ah = (float)g.currentAtlas->texture().height;
                gq.u0 = (g.position.x + 0.5f) / aw;
                gq.u1 = (g.position.x + g.size.x - 0.5f) / aw;
                gq.v0 = (g.position.y + 0.5f) / ah;
                gq.v1 = (g.position.y + g.size.y - 0.5f) / ah;
                gq.use = 1.0f;
            }
        }
    }

    RectGPU::PushInstance(
        { r.Pos.x - off, r.Pos.y - off },
        { r.Size.x + off * 2, r.Size.y + off * 2 },
        r.Roundness, hasBorder ? (float)r.BorderThickness : 0.0f, off,
        { r.Color.r, r.Color.g, r.Color.b, fillA },
        { r.BorderColor.r, r.BorderColor.g, r.BorderColor.b, borderA },
        r.Rotation, { r.Origin.x + off, r.Origin.y + off }, qt,
        ((GetCurrentContext()->clipping and !GetCurrentContext()->clipStack.empty()) ? GetCurrentContext()->clipStack.back() : -1),
        r.BackgroundShape,
        gq,
        r.GradientRotation
    );
}

void FlushRectanglesBatch() {
	auto& v = GetCurrentContext()->insts;
	if (v.empty()) return;

	#ifdef SIMPLEUI_MOBILE
		if (SIMPLEUI_CORE::GetCurrentCoreContext()->inBackground) {
			v.clear();
			return;
		}

		if (!RectGPU::vao) RectGPU::Init();
	#endif


	if (GetCurrentContext()->updateStaticShader) {
		GetCurrentContext()->shaderObject = GetShader(GetCurrentContext()->rectangleRoundnessShader);
		GetCurrentContext()->locsReady = false;
	}

	if (!RectGPU::vao) RectGPU::Init();

	glUseProgram(GetCurrentContext()->shaderObject.id);

	if (!GetCurrentContext()->locsReady) {
		GetCurrentContext()->mvpLoc = glGetUniformLocation(GetCurrentContext()->shaderObject.id, "mvp");
		GetCurrentContext()->diffuseLoc = glGetUniformLocation(GetCurrentContext()->shaderObject.id, "colDiffuse");
#ifdef GLES30
		int tex0Loc = glGetUniformLocation(GetCurrentContext()->shaderObject.id, "texture0");
		int gradLoc = glGetUniformLocation(GetCurrentContext()->shaderObject.id, "gradientTex");
		int clipLoc = glGetUniformLocation(GetCurrentContext()->shaderObject.id, "clipTex");
		if (tex0Loc >= 0) glUniform1i(tex0Loc, 0);
		if (gradLoc >= 0) glUniform1i(gradLoc, 1);
		if (clipLoc >= 0) glUniform1i(clipLoc, 2);
#endif
		GetCurrentContext()->locsReady = true;
	}
	GetCurrentContext()->updateStaticShader = false;

	if (!GetCurrentContext()->clips.empty()) {
		size_t bytes = GetCurrentContext()->clips.size() * sizeof(GetCurrentContext()->clips[0]);
		RectGPU::UploadClips(GetCurrentContext()->clips.data(), bytes);
	}

	GLuint texId = GetCurrentContext()->currentBatchTexture ? GetCurrentContext()->currentBatchTexture : SIMPLEUI_CORE::GetCurrentCoreContext()->white.id;
	GLuint gradId = RectGPU::gradientAtlasId ? RectGPU::gradientAtlasId : SIMPLEUI_CORE::GetCurrentCoreContext()->white.id;

#ifndef GLES30
	glProgramUniformMatrix4fv(GetCurrentContext()->shaderObject.id, GetCurrentContext()->mvpLoc, 1, GL_FALSE, SIMPLEUI_CORE::GetCurrentCoreContext()->mvp);
	if (GetCurrentContext()->diffuseLoc >= 0) glProgramUniform4f(GetCurrentContext()->shaderObject.id, GetCurrentContext()->diffuseLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	glBindTextureUnit(0, texId);
	glBindTextureUnit(1, gradId);

	glBindVertexArray(RectGPU::vao);

	size_t done = 0;
	while (done < v.size()) {
		int n = (int)std::min<size_t>(RectGPU::MaxQuads, v.size() - done);
		if (RectGPU::vboCursor + n > RectGPU::RingCapacity) RectGPU::vboCursor = 0;

		glNamedBufferSubData(RectGPU::vbo, (GLintptr)RectGPU::vboCursor * sizeof(RectInstance), (GLsizeiptr)n * sizeof(RectInstance), v.data() + done);
		glDrawElementsInstancedBaseInstance(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, n, (GLuint)RectGPU::vboCursor);

		RectGPU::vboCursor += n;
		done += n;
	}

	glBindVertexArray(0);
#else
	glUniformMatrix4fv(GetCurrentContext()->mvpLoc, 1, GL_FALSE, SIMPLEUI_CORE::GetCurrentCoreContext()->mvp);
	if (GetCurrentContext()->diffuseLoc >= 0) glUniform4f(GetCurrentContext()->diffuseLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texId);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, gradId);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, RectGPU::clipTex);

	glBindVertexArray(RectGPU::vao);
	glBindBuffer(GL_ARRAY_BUFFER, RectGPU::vbo);

	size_t done = 0;
	while (done < v.size()) {
		int n = (int)std::min<size_t>(RectGPU::MaxQuads, v.size() - done);

		glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)RectGPU::MaxQuads * sizeof(RectInstance), nullptr, GL_DYNAMIC_DRAW);
		glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)n * sizeof(RectInstance), v.data() + done);
		glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, n);

		done += n;
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glActiveTexture(GL_TEXTURE0);
#endif

	v.clear();
	GetCurrentContext()->currentBatchTexture = 0;
	GetCurrentContext()->currentBatchGradientAtlas = 0;
	RectGPU::gradientAtlasId = 0;
}


//!////////////////////////////////////////////////////////////
//!                      OBJECT2D PART                       //
//!////////////////////////////////////////////////////////////


void Object2D::SameUpdate() {
    lastActive = Active;

    if (lastZIndex != ZIndex) {
        lastZIndex = ZIndex;

        if (Parent) {
            Parent->updateChildrenZIndex = true;
        }
    }

    childrenAddedInFrame.clear();
    childrenRemovedInFrame.clear();

    ClipIndex = GetCurrentContext()->clipStack.empty() ? -1 : GetCurrentContext()->clipStack.back();
}

void Object2D::UpdateRealObject2Dsize() {
    float accScaleX = Size.x;
    float accScaleY = Size.y;
    float accOffsetX = std::roundf(SizeOffset.x);
    float accOffsetY = std::roundf(SizeOffset.y);

    Instance* current = Parent;
    SIMPLEUI_CORE::Vector2 baseSizePx = {
        std::roundf(static_cast<float>(GetCurrentContext()->winWidth)),
        std::roundf(static_cast<float>(GetCurrentContext()->winHeight))
    };

    while (current) {
        if (!Is2DInheritor(current->Class)) {
            current = current->Parent;
            continue;
        }

        Object2D* parent2D = static_cast<Object2D*>(current);

        if (parent2D->__ParentObject) {
            break;
        }

        if (parent2D->lastFrameUpdatedRealProps == GetCurrentContext()->framesSinceStart) {
            baseSizePx = {
                std::roundf(parent2D->RealSize.x),
                std::roundf(parent2D->RealSize.y)
            };
            break;
        }

        accOffsetX = std::roundf(std::roundf(parent2D->SizeOffset.x * accScaleX) + accOffsetX);
        accOffsetY = std::roundf(std::roundf(parent2D->SizeOffset.y * accScaleY) + accOffsetY);
        accScaleX *= parent2D->Size.x;
        accScaleY *= parent2D->Size.y;

        current = parent2D->Parent;
    }

    RealSize = {
        std::roundf(baseSizePx.x * accScaleX + accOffsetX),
        std::roundf(baseSizePx.y * accScaleY + accOffsetY)
    };
}

void Object2D::UpdateRealObject2Dposition() {
    SIMPLEUI_CORE::Vector2 mySizePx = {
        std::roundf(RealSize.x),
        std::roundf(RealSize.y)
    };

    SIMPLEUI_CORE::Vector2 myOriginPx = {
        std::roundf(mySizePx.x * Origin.x + OriginOffset.x),
        std::roundf(mySizePx.y * Origin.y + OriginOffset.y)
    };

    SIMPLEUI_CORE::Vector2 trackedPoint = myOriginPx;
    float totalRot = Rotation;

    Object2D* child = this;
    Instance* curr = Parent;

    while (curr) {
        if (!Is2DInheritor(curr)) {
            curr = curr->Parent;
            continue;
        }

        Object2D* parent = static_cast<Object2D*>(curr);

        SIMPLEUI_CORE::Vector2 parentSizePx = {
            std::roundf(parent->RealSize.x),
            std::roundf(parent->RealSize.y)
        };

        SIMPLEUI_CORE::Vector2 childSizePx = {
            std::roundf(child->RealSize.x),
            std::roundf(child->RealSize.y)
        };

        SIMPLEUI_CORE::Vector2 childAnchorPx = {
            std::roundf(childSizePx.x * child->AnchorPosition.x + child->AnchorPositionOffset.x),
            std::roundf(childSizePx.y * child->AnchorPosition.y + child->AnchorPositionOffset.y)
        };

        SIMPLEUI_CORE::Vector2 childLocalTopLeft = {
            std::roundf(parentSizePx.x * child->Position.x + child->PositionOffset.x - childAnchorPx.x),
            std::roundf(parentSizePx.y * child->Position.y + child->PositionOffset.y - childAnchorPx.y)
        };

        if (parent->Class == SCROLLFRAME) {
            SIMPLEUI_CORE::Vector2 canvasPx = GetCanvasRealPos(parent);
            childLocalTopLeft.x = std::roundf(childLocalTopLeft.x - std::roundf(canvasPx.x));
            childLocalTopLeft.y = std::roundf(childLocalTopLeft.y - std::roundf(canvasPx.y));
        }

        SIMPLEUI_CORE::Vector2 pointInParent = {
            std::roundf(childLocalTopLeft.x + trackedPoint.x),
            std::roundf(childLocalTopLeft.y + trackedPoint.y)
        };

        SIMPLEUI_CORE::Vector2 parentOriginPx = {
            std::roundf(parentSizePx.x * parent->Origin.x + parent->OriginOffset.x),
            std::roundf(parentSizePx.y * parent->Origin.y + parent->OriginOffset.y)
        };

        float dx = std::roundf(pointInParent.x - parentOriginPx.x);
        float dy = std::roundf(pointInParent.y - parentOriginPx.y);

        if (parent->lastFrameUpdatedRealProps == GetCurrentContext()->framesSinceStart) {
            float cosA = 1.0f;
            float sinA = 0.0f;
            if (parent->RealRotation != 0.0f) {
                float rad = parent->RealRotation * (3.1415926535f / 180.0f);
                cosA = std::cos(rad);
                sinA = std::sin(rad);
            }
            float rotX = std::roundf(dx * cosA - dy * sinA);
            float rotY = std::roundf(dx * sinA + dy * cosA);

            SIMPLEUI_CORE::Vector2 worldOrigin = {
                std::roundf(std::roundf(parent->RealPos.x) + parentOriginPx.x + rotX),
                std::roundf(std::roundf(parent->RealPos.y) + parentOriginPx.y + rotY)
            };

            RealPos = {
                std::roundf(worldOrigin.x - myOriginPx.x),
                std::roundf(worldOrigin.y - myOriginPx.y)
            };
            RealRotation = totalRot + parent->RealRotation;
            return;
        }

        float cosA = 1.0f;
        float sinA = 0.0f;
        if (parent->Rotation != 0.0f) {
            float rad = parent->Rotation * (3.1415926535f / 180.0f);
            cosA = std::cos(rad);
            sinA = std::sin(rad);
        }

        float rotX = std::roundf(dx * cosA - dy * sinA);
        float rotY = std::roundf(dx * sinA + dy * cosA);

        trackedPoint = {
            std::roundf(parentOriginPx.x + rotX),
            std::roundf(parentOriginPx.y + rotY)
        };

        totalRot += parent->Rotation;

        child = parent;
        curr = curr->Parent;
    }

    SIMPLEUI_CORE::Vector2 rootSizePx = {
        std::roundf(static_cast<float>(GetCurrentContext()->winWidth)),
        std::roundf(static_cast<float>(GetCurrentContext()->winHeight))
    };

    SIMPLEUI_CORE::Vector2 childSizePx = {
        std::roundf(child->RealSize.x),
        std::roundf(child->RealSize.y)
    };

    SIMPLEUI_CORE::Vector2 childAnchorPx = {
        std::roundf(childSizePx.x * child->AnchorPosition.x + child->AnchorPositionOffset.x),
        std::roundf(childSizePx.y * child->AnchorPosition.y + child->AnchorPositionOffset.y)
    };

    SIMPLEUI_CORE::Vector2 rootTopLeft = {
        std::roundf(rootSizePx.x * child->Position.x + child->PositionOffset.x - childAnchorPx.x),
        std::roundf(rootSizePx.y * child->Position.y + child->PositionOffset.y - childAnchorPx.y)
    };

    SIMPLEUI_CORE::Vector2 worldOrigin = {
        std::roundf(rootTopLeft.x + trackedPoint.x),
        std::roundf(rootTopLeft.y + trackedPoint.y)
    };

    RealPos = {
        std::roundf(worldOrigin.x - myOriginPx.x),
        std::roundf(worldOrigin.y - myOriginPx.y)
    };
    RealRotation = totalRot;
}

bool Object2D::EECenterAllowed() {
    return 
    (EnterEventCondition == SUI_EEC::EEC_DEFAULT ? this == GetCurrentContext()->HigherObject :
        (EnterEventCondition == SUI_EEC::EEC_EVERY_ENTER ? true :
            EnterEventCondition == SUI_EEC::EEC_IF_DESCENDANT_HIGHER ? 
            (
                (GetCurrentContext()->HigherObject == this and GetCurrentContext()->HigherObject != nullptr) or (GetCurrentContext()->HigherObject and GetCurrentContext()->HigherObject != this and GetCurrentContext()->HigherObject->IsDescendantOf(this))
            ) : false)
        );
}

void Object2D::UpdateAllVectorPointers() {
    PositionOffset.parentalObj = this;
    AnchorPositionOffset.parentalObj = this;
    Position.parentalObj = this;
    AnchorPosition.parentalObj = this;
    Size.parentalObj = this;
    SizeOffset.parentalObj = this;
}

bool Object2D::PointInClipChain(int idx, SIMPLEUI_CORE::Vector2 p) {
    while (idx >= 0) {
        const SIMPLEUI_CONTEXT::ClipDesc& d = GetCurrentContext()->clips[idx];
        float dx = p.x - d.cx;
        float dy = p.y - d.cy;
        float lx = fabsf(dx * d.cosA + dy * d.sinA);
        float ly = fabsf(-dx * d.sinA + dy * d.cosA);
        if (lx > d.hw or ly > d.hh) return false;
        if (d.radius > 0.0f) {
            float qx = lx - (d.hw - d.radius);
            float qy = ly - (d.hh - d.radius);
            if (qx > 0.0f and qy > 0.0f and qx * qx + qy * qy > d.radius * d.radius) return false;
        }
        idx = (int)d.parent;
    }
    return true;
}

Object2D::Object2D(bool a) : Instance(a) {
    Name = DefaultName;
    Class = DefaultClass;

    UpdateAncestorWhichParentIsScroll();
};

Object2D::Object2D(Instance* p) : Instance(p) {
    Name = DefaultName;
    Class = DefaultClass;

    UpdateAncestorWhichParentIsScroll();
}

SIMPLEUI_CORE::Vector2 Object2D::GetMousePosition() {
    SIMPLEUI_CORE::Vector2 mousePos = GetCurrentContext()->mousePosition;
    return { (mousePos.x - RealPos.x) / RealSize.x, (mousePos.y - RealPos.y) / RealSize.y };
}

// Get bounds of background (Requires calculated size and position)
SIMPLEUI_CORE::Rectangle Object2D::GetRotatedBounds() {
    SIMPLEUI_CORE::Vector2 pos = RealPos;
    SIMPLEUI_CORE::Vector2 size = RealSize;
    if (RealRotation == 0.0f) return { pos.x, pos.y, size.x, size.y };

    float sn = sinf(RealRotation * DEG2RAD);
    float cs = cosf(RealRotation * DEG2RAD);
    float ox = pos.x + Origin.x * size.x + OriginOffset.x;
    float oy = pos.y + Origin.y * size.y + OriginOffset.y;

    float xs[4] = { pos.x, pos.x + size.x, pos.x + size.x, pos.x };
    float ys[4] = { pos.y, pos.y, pos.y + size.y, pos.y + size.y };

    float minX = FLT_MAX, minY = FLT_MAX, maxX = -FLT_MAX, maxY = -FLT_MAX;

    for (int i = 0; i < 4; i++) {
        float dx = xs[i] - ox;
        float dy = ys[i] - oy;
        float rx = ox + dx * cs - dy * sn;
        float ry = oy + dx * sn + dy * cs;
        minX = std::min(minX, rx);
        maxX = std::max(maxX, rx);
        minY = std::min(minY, ry);
        maxY = std::max(maxY, ry);
    }

    return { minX, minY, maxX - minX, maxY - minY };
}

void Object2D::Draw() {
    if (!Visible) return;
    if (BackgroundTransparency >= 1.0f and (BorderThickness == 0 or BorderTransparency >= 1.0f)) return;

    float bt = (float)BorderThickness;
    if (RealRotation == 0.0f) {
        if (RealPos.x + RealSize.x + bt < 0 or RealPos.x - bt > GetCurrentContext()->winWidth or RealPos.y + RealSize.y + bt < 0 or RealPos.y - bt > GetCurrentContext()->winHeight) return;
    } else {
        SIMPLEUI_CORE::Rectangle b = GetRotatedBounds();
        if (b.x + b.width + bt < 0 or b.x - bt > GetCurrentContext()->winWidth or b.y + b.height + bt < 0 or b.y - bt > GetCurrentContext()->winHeight) return;
    }

    RoundRectData rec = {
        RealPos, RealSize,
        BackgroundColor, BorderColor,
        BackgroundTransparency, Roundness, BorderTransparency,
        BorderThickness,
        RealRotation,
        {Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
    };

    rec.borderType = BorderType;
    rec.BackgroundShape = BackgroundShape;
    rec.GradientIndex = BackgroundGradientIndex;
    rec.GradientRotation = BackgroundGradientRotation;

    DrawRoundRectBatch(rec);
}

bool Object2D::PointInObject(SIMPLEUI_CORE::Vector2 pos) {
    if (!GetCurrentContext()->mouseOnWindow) return false;

    if (!PointInClipChain(ClipIndex, pos)) return false;

    float px = pos.x;
    float py = pos.y;

    if (RealRotation != 0.0f) {
        float ox = RealPos.x + Origin.x * RealSize.x + OriginOffset.x;
        float oy = RealPos.y + Origin.y * RealSize.y + OriginOffset.y;
        float sn = sinf(RealRotation * DEG2RAD);
        float cs = cosf(RealRotation * DEG2RAD);
        float dx = pos.x - ox;
        float dy = pos.y - oy;
        px = ox + dx * cs + dy * sn;
        py = oy - dx * sn + dy * cs;
    }

    return px >= RealPos.x and px <= RealPos.x + RealSize.x and
        py >= RealPos.y and py <= RealPos.y + RealSize.y;
}

void Object2D::Update(bool posOrSizeChanged) {
    if (lastUpdateFrame == GetCurrentContext()->framesSinceStart) return;
    lastUpdateFrame = GetCurrentContext()->framesSinceStart;

    if (lastVisible != Visible) {
        GetCurrentContext()->sceneDirty = true;
        lastVisible = Visible;
    }

    if (!Visible) {
        if (posOrSizeChanged or posOrSizeChangedResult or Rotation != lastRotation) updateWhenWillBeVisible = true;
        return;
    }

    EventHandler();
    if (GetCurrentContext()->deletedObjectsByID[UniqueID]) return;

    SameUpdate();

    if (updateChildrenZIndex) {
        UpdateChildren(this);
    }

    bool dirty = posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation;

    if (dirty) {
        lastRotation = Rotation;
        UpdateRealObject2Dsize();
        UpdateRealObject2Dposition();
        lastFrameUpdatedRealProps = GetCurrentContext()->framesSinceStart;
    }

    Draw();

    bool tempRes = dirty;
    posOrSizeChangedResult = false;
    updateWhenWillBeVisible = false;

    bool c = ClipDescendants;

    if (c) {
        SIMPLEUI_CONTEXT::ClipData clip = {
            RealPos.x, RealPos.y, RealSize.x, RealSize.y, 
            Roundness, RealRotation, 
            {Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
        };

        GetCurrentContext()->PushClip(clip);
    }
    for (int i = 0; i < Children.size(); i++) {
        Instance* child = Children[i];
        child->Update(tempRes);
    }

    if (c) GetCurrentContext()->PopClip();
}

Object2D* Object2D::Clone() const {
    Object2D* i = new Object2D(*this);
    i->UpdateAllVectorPointers();
    i->posOrSizeChangedResult = true;

    i->BasicCloneOperation(const_cast<Object2D*>(this));

    return i;
}

Object2D* Object2D::New(Instance* parent) {
    Object2D* i = new Object2D(parent);
    return i;
}

void Object2D::PosOrSizeChanged() {
	GetCurrentContext()->sceneDirty = true;
	posOrSizeChangedResult = true;

	Instance* scrollChild = (Parent and Parent->Class == SCROLLFRAME ? this : GetAncestorWhichParentIsScrollFrame(this));

	if (scrollChild) {
		static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
	}
}

void UpdateObject2DVector(Object2D* o) {
	o->VectorChanged();
}

void Object2D::UpdateAncestorWhichParentIsScroll() {
	Instance* scrollChild = ((this->Parent and this->Parent->Class == SCROLLFRAME) ? this : GetAncestorWhichParentIsScrollFrame(this));

	if (scrollChild) {
		static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
	}
}

void Object2D::EventHandler() {
	if (events.empty()) return;

	bool mouseOnObject = false;
	bool mouseCalculated = false;
	bool hasStartHold1 = false;
	bool hasStartHold2 = false;
	bool hasStartHold3 = false;

	std::function<void(Instance*)> mouseReleased1;
	std::function<void(Instance*)> mouseReleased2;
	std::function<void(Instance*)> mouseReleased3;

	Instance* HigherObject = GetCurrentContext()->HigherObject;
	Instance* PreviousHigherObject = GetCurrentContext()->PreviousHigherObject;

	for (const auto& [id, type, func, mouse] : events) {
		switch (type) {
			case TICK: {
				func(this);
				break;
			} case MOUSE_ENTER: {
				bool entered = false;
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
					mouseCalculated = true;
				}

				if (mouseOnObject) {
					bool enterAllowed = EECenterAllowed();

					if (Visible and ((HigherObject == this and PreviousHigherObject != this) or enterAllowed)) {
						entered = true;
					}
				}

				if (entered and !MouseEntered) {
					MouseEntered = true;
					func(this);
				}
				break;
			} case MOUSE_LEAVE: {
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
					mouseCalculated = true;
				}

				bool enterAllowed = EECenterAllowed();

				if (MouseEntered and (!Visible or !mouseOnObject or !enterAllowed)) {
					MouseEntered = false;
					func(this);
				}
				break;
			} case MOUSE_CLICK: {
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
					mouseCalculated = true;
				}

				if (IsMouseButtonPressed(mouse) and mouseOnObject and HigherObject == this) {
					func(this);
				}
				break;
			} case MOUSE_HOLD_START: {
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
					mouseCalculated = true;
				}

				if (IsMouseButtonPressed(mouse) and mouseOnObject and HigherObject == this) {
					if (mouse == MOUSE_LEFT) {
						startedOnObject1 = true;
					} else if (mouse == MOUSE_RIGHT) {
						startedOnObject2 = true;
					} else if (mouse == MOUSE_MIDDLE) {
						startedOnObject3 = true;
					}
					func(this);
				}

				if (mouse == MOUSE_LEFT) {
					hasStartHold1 = true;
				} else if (mouse == MOUSE_RIGHT) {
					hasStartHold2 = true;
				} else if (mouse == MOUSE_MIDDLE) {
					hasStartHold3 = true;
				}

				break;
			} case MOUSE_HOLD_END: {
				if (IsMouseButtonReleased(mouse)) {
					if (mouse == MOUSE_LEFT) {
						mouseReleased1 = func;
					} else if (mouse == MOUSE_RIGHT) {
						mouseReleased2 = func;
					} else if (mouse == MOUSE_MIDDLE) {
						mouseReleased3 = func;
					}
				}
				break;
			} case CHILD_ADDED: {
				for (auto& [id, ptr] : childrenAddedInFrame) {
					func(this, (GetCurrentContext()->deletedObjectsByID[id] ? nullptr : ptr));
				}
				
				break;
			} case CHILD_REMOVED: {
				for (auto& [id, ptr] : childrenRemovedInFrame) {
					func(this, (GetCurrentContext()->deletedObjectsByID[id] ? nullptr : ptr));
				}
				break;
			} case TEXT_CHANGED: {
				if (Class == TEXTLABEL) {
					if (static_cast<TextLabel*>(this)->Text.isChanged()) {
						func(this);
					}
				} else if (Class == TEXTBOX) {
					if (static_cast<TextBox*>(this)->Text.isChanged()) {
						func(this);
					}
				}
				break;
			}
		}
	}

	if (not hasStartHold1 and IsMouseButtonPressed(MOUSE_LEFT) and HigherObject == this) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) {
			startedOnObject1 = true;
		}
	}

	if (not hasStartHold2 and IsMouseButtonPressed(MOUSE_RIGHT) and HigherObject == this) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) {
			startedOnObject2 = true;
		}
	}

	if (not hasStartHold3 and IsMouseButtonPressed(MOUSE_MIDDLE) and HigherObject == this) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) {
			startedOnObject3 = true;
		}
	}

	if (mouseReleased1 and startedOnObject1) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) mouseReleased1(this);
	}
	if (mouseReleased2 and startedOnObject2) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) mouseReleased2(this);
	}
	if (mouseReleased3 and startedOnObject3) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(GetCurrentContext()->mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) mouseReleased3(this);
	}

	if (IsMouseButtonReleased(MOUSE_LEFT)) {
		startedOnObject1 = false;
	}
	if (IsMouseButtonReleased(MOUSE_RIGHT)) {
		startedOnObject2 = false;
	}
	if (IsMouseButtonReleased(MOUSE_MIDDLE)) {
		startedOnObject3 = false;
	}
}

//!////////////////////////////////////////////////////////////
//!                      SCROLLFRAME PART                    //
//!////////////////////////////////////////////////////////////


void ScrollFrame::SortSector(ScrollSector* s) {
    std::stable_sort(s->Objects.begin(), s->Objects.end(), [](std::pair<long, Instance*> a, std::pair<long, Instance*> b) {
        int zA = 0;
        int zB = 0;

        if (Is2DInheritor(a.second->Class)) {
            zA = static_cast<Object2D*>(a.second)->ZIndex;
        }

        if (Is2DInheritor(b.second->Class)) {
            zB = static_cast<Object2D*>(b.second)->ZIndex;
        }

        return zA < zB;
    });
}

void ScrollFrame::SectorsAddChild(Instance* child) {
    if (!child) return;

    UpdateSectors(child);

    if (child->HasEvent(TICK)) {
        Tick.push_back({child->UniqueID, child});
        isTick.insert({ child->UniqueID, child });
    }
}

void ScrollFrame::SectorsRemoveChild(long childID) {
    if (childID == -1) return;

    auto it = SectorsOnObject.find(childID);
    if (it != SectorsOnObject.end()) {
        for (ScrollSector* sector : it->second) {
            for (int i = 0; i < sector->Objects.size(); i++) {
                if (sector->Objects[i].first == childID) {
                    sector->Objects.erase(sector->Objects.begin() + i);
                    break;
                }
            }
        }
        SectorsOnObject.erase(it);
        SectorRectOnObject.erase(childID);
    }

    auto it2 = isTick.find(childID);
    if (it2 != isTick.end()) {
        Instance* ptr = it2->second;
        isTick.erase(it2);
        for (int i = 0; i < Tick.size(); i++) {
            if (Tick[i].second == ptr) {
                Tick.erase(Tick.begin() + i);
                break;
            }
        }
    }
}

void ScrollFrame::AccumulateBounds(Instance* obj, float px, float py, float pw, float ph, float& minX, float& minY, float& maxX, float& maxY) {
    float cx = px;
    float cy = py;
    float cw = pw;
    float ch = ph;

    bool next = true;

    if (Is2DInheritor(obj)) {
        Object2D* o = static_cast<Object2D*>(obj);

        float w = std::roundf(pw * o->Size.x + o->SizeOffset.x);
        float h = std::roundf(ph * o->Size.y + o->SizeOffset.y);

        float ax = std::roundf(w * o->AnchorPosition.x + o->AnchorPositionOffset.x);
        float ay = std::roundf(h * o->AnchorPosition.y + o->AnchorPositionOffset.y);

        float x = px + std::roundf(pw * o->Position.x + o->PositionOffset.x - ax);
        float y = py + std::roundf(ph * o->Position.y + o->PositionOffset.y - ay);

        minX = std::min(minX, x);
        minY = std::min(minY, y);
        maxX = std::max(maxX, x + w);
        maxY = std::max(maxY, y + h);

        cx = x;
        cy = y;
        cw = w;
        ch = h;

        if (o->ClipDescendants) next = false;
    }

    if (next) {
        for (Instance* child : obj->Children) {
            AccumulateBounds(child, cx, cy, cw, ch, minX, minY, maxX, maxY);
        }
    }
}

bool ScrollFrame::GetSectorRect(Instance* generalObj, std::array<int, 4>& out) const {
    float minX = FLT_MAX;
    float minY = FLT_MAX;
    float maxX = -FLT_MAX;
    float maxY = -FLT_MAX;

    SIMPLEUI_CORE::Vector2 base = {
        std::max<float>(RealSize.x, CanvasSize.x * RealSize.x + CanvasSizeOffset.x),
        std::max<float>(RealSize.y, CanvasSize.y * RealSize.y + CanvasSizeOffset.y)
    };
    AccumulateBounds(generalObj, 0, 0, base.x, base.y, minX, minY, maxX, maxY);

    if (minX > maxX or minY > maxY) return false;

    out[0] = (int)std::floor(minX / GridSectorSize);
    out[1] = (int)std::floor(maxX / GridSectorSize);
    out[2] = (int)std::floor(minY / GridSectorSize);
    out[3] = (int)std::floor(maxY / GridSectorSize);
    return true;
}

void ScrollFrame::AddObjToSector(Instance* obj, int x, int y) {
    ScrollSector* sector = nullptr;
    auto it1 = Grid.find(x);
    bool founded = false;

    if (it1 != Grid.end()) {
        auto it2 = it1->second.find(y);
        if (it2 != it1->second.end()) {
            sector = it2->second;
            founded = true;
        }
    } else {
        Grid[x] = {};
    }

    if (not founded) {
        sector = new ScrollSector();
        sector->X = x;
        sector->Y = y;

        Grid[x][y] = sector;
        sectorsDirty = true;
    }

    sector->Objects.push_back({ obj->UniqueID, obj });
    sector->needSort = true;

    auto it3 = SectorsOnObject.find(obj->UniqueID);

    if (it3 == SectorsOnObject.end()) {
        SectorsOnObject[obj->UniqueID] = { sector };
    } else {
        SectorsOnObject[obj->UniqueID].push_back(sector);
    }
}

void ScrollFrame::CheckAndUpdateCurrentSectors(bool force) {
    SIMPLEUI_CORE::Vector2 fullSize = RealSize;
    SIMPLEUI_CORE::Vector2 fullPos = { CanvasPosition.x * RealSize.x + CanvasPositionOffset.x, CanvasPosition.y * RealSize.y + CanvasPositionOffset.y };

    if (force or lastVisible != Visible or GetCurrentContext()->windowSizeChanged or lastFullSize.x != fullSize.x or lastFullSize.y != fullSize.y or
        lastCanvasFullPosition.x != fullPos.x or lastCanvasFullPosition.y != fullPos.y or sectorsDirty) {
        lastFullSize = fullSize;
        lastCanvasFullPosition = fullPos;
        lastVisible = Visible;
        sectorsDirty = false;
        sectorsOnView.clear();
        SIMPLEUI_CORE::Vector2 pos = fullPos;
        SIMPLEUI_CORE::Vector2 lastpos = { fullPos.x + fullSize.x, fullPos.y + fullSize.y };

        SIMPLEUI_CORE::Vector2 start = {
            std::floor(pos.x / GridSectorSize),
            std::floor(pos.y / GridSectorSize)
        };

        SIMPLEUI_CORE::Vector2 end = {
            std::ceil(lastpos.x / GridSectorSize),
            std::ceil(lastpos.y / GridSectorSize)
        };

        for (int i = start.x; i <= end.x; i++) {
            for (int j = start.y; j <= end.y; j++) {
                ScrollSector* s = nullptr;
                auto f = Grid.find(i);
                if (f == Grid.end()) {
                    continue;
                }

                auto f2 = f->second.find(j);

                if (f2 == f->second.end()) {
                    continue;
                } else {
                    s = f2->second;
                }

                sectorsOnView.push_back(s);
            }
        }
    }
}

void ScrollFrame::SecUpd(Instance* child) {
    if (!child) return;

    std::array<int, 4> rect;
    bool hasRect = GetSectorRect(child, rect);

    auto checkIt = SectorsOnObject.find(child->UniqueID);
    if (checkIt == SectorsOnObject.end()) {
        checkIt = SectorsOnObject.insert({ child->UniqueID, {} }).first;
    } else {
        auto rc = SectorRectOnObject.find(child->UniqueID);
        if (hasRect and rc != SectorRectOnObject.end() and rc->second == rect) return;

        for (ScrollSector* sector : checkIt->second) {
            for (int i = 0; i < sector->Objects.size(); i++) {
                if (sector->Objects[i].first == child->UniqueID) {
                    sector->Objects.erase(sector->Objects.begin() + i);
                    break;
                }
            }
        }

        checkIt->second.clear();
    }

    if (!hasRect) {
        SectorRectOnObject.erase(child->UniqueID);
        return;
    }

    SectorRectOnObject[child->UniqueID] = rect;

    for (int i = rect[0]; i <= rect[1]; i++) {
        for (int j = rect[2]; j <= rect[3]; j++) {
            AddObjToSector(child, i, j);
        }
    }
}

ScrollFrame::ScrollFrame(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; EnterEventCondition = EEC_IF_DESCENDANT_HIGHER; Active = true; ClipDescendants = true; };
ScrollFrame::ScrollFrame(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; EnterEventCondition = EEC_IF_DESCENDANT_HIGHER; Active = true; ClipDescendants = true; }
ScrollFrame::~ScrollFrame() {
    for (auto& _ : Grid) {
        for (auto& [_, s] : _.second) {
            delete s;
        }
    }
}

void ScrollFrame::UpdateSectors(Instance* child) {
    if (child->inSectorQueue) return;
    child->inSectorQueue = true;
    toUpdateSectors.push_back({ child->UniqueID, child });
}

void ScrollFrame::UpdateObjectTickState(Instance* child) {
    auto it = isTick.find(child->UniqueID);
    bool hasTick = child->HasEvent(TICK);

    if (hasTick and it == isTick.end()) {
        isTick.insert({ child->UniqueID, child });
        Tick.push_back({child->UniqueID, child});
    } else if (!hasTick and it != isTick.end()) {
        isTick.erase(it);
        for (int i = 0; i < Tick.size(); i++) {
            if (Tick[i].second == child) {
                Tick.erase(Tick.begin() + i);
                break;
            }
        }
    }
}

void ScrollFrame::Draw(bool posOrSizeChanged) {
    Object2D::Draw();

    bool tempRes = posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation;
    lastRotation = Rotation;
    posOrSizeChangedResult = false;
    updateWhenWillBeVisible = false;

    if (ClipDescendants) {
        SIMPLEUI_CONTEXT::ClipData clip = {
            RealPos.x, RealPos.y, RealSize.x, RealSize.y, 
            Roundness, RealRotation, 
            {Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
        };
        
        GetCurrentContext()->PushClip(clip);

        for (auto& [id, ptr] : toUpdateSectors) {
            if (GetCurrentContext()->deletedObjectsByID[id]) continue;
            ptr->inSectorQueue = false;
            if (ptr->Parent != this) continue;
            SecUpd(ptr);
        }

        toUpdateSectors.clear();

        CheckAndUpdateCurrentSectors();

        for (ScrollSector* s : sectorsOnView) {
            if (s->lastFrameSorted < GetCurrentContext()->framesSinceStart and s->needSort) {
                s->needSort = false;
                s->lastFrameSorted = GetCurrentContext()->framesSinceStart;
                SortSector(s);
            }
            
            for (auto& [id, ptr] : s->Objects) {
                if (GetCurrentContext()->deletedObjectsByID[id]) continue;
                ptr->Update(tempRes);
            }
        }

        for (auto& [id, ptr] : Tick) {
            if (GetCurrentContext()->deletedObjectsByID[id]) continue;
            ptr->Update(tempRes);
        }

        GetCurrentContext()->PopClip();
    } else {
        for (Instance* child : Children) {
            child->Update(tempRes);
        }
    }

    if (SliderTransparency != 1 and SliderSize != 0) {
        if (CanvasSize.y > 1 or CanvasSizeOffset.y > RealSize.y) {
            if (Direction == 'Y' or Direction == 'B') {
                float totalContentHeight = CanvasSizeOffset.y + CanvasSize.y * RealSize.y;
                if (totalContentHeight < RealSize.y) totalContentHeight = RealSize.y;

                float sliderHeight = RealSize.y * (RealSize.y / totalContentHeight);
                if (sliderHeight > RealSize.y) sliderHeight = RealSize.y;

                float maxScrollY = totalContentHeight - RealSize.y;
                float currentScrollY = (RealSize.y * CanvasPosition.y) + CanvasPositionOffset.y;

                float sliderY = RealPos.y;
                if (maxScrollY > 0) {
                    sliderY += (RealSize.y - sliderHeight) * (currentScrollY / maxScrollY);
                }

                SIMPLEUI_CORE::Vector2 firstPoint = { RealPos.x + RealSize.x - SliderSize * 0.6f, sliderY };
                SIMPLEUI_CORE::Vector2 secondPoint = { firstPoint.x, sliderY + sliderHeight };
                SIMPLEUI_CORE::Vector2 o = {
                    Origin.x * RealSize.x + OriginOffset.x,
                    Origin.y * RealSize.y + OriginOffset.y
                };
                SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(firstPoint, secondPoint, SliderSize, { SliderColor.r, SliderColor.g, SliderColor.b, (unsigned char)(SliderColor.a * (1 - SliderTransparency)) }, RealPos, o, RealRotation, SliderRoundness);
            }
        }

        if (CanvasSize.x > 1 or CanvasSizeOffset.x > RealSize.x) {
            if (Direction == 'X' or Direction == 'B') {
                float totalContentWidth = CanvasSizeOffset.x + CanvasSize.x * RealSize.x;
                if (totalContentWidth < RealSize.x) totalContentWidth = RealSize.x;

                float sliderWidth = RealSize.x * (RealSize.x / totalContentWidth);
                if (sliderWidth > RealSize.x) sliderWidth = RealSize.x;

                float maxScrollX = totalContentWidth - RealSize.x;
                float currentScrollX = (RealSize.x * CanvasPosition.x) + CanvasPositionOffset.x;

                float sliderX = RealPos.x;
                if (maxScrollX > 0) {
                    sliderX += (RealSize.x - sliderWidth) * (currentScrollX / maxScrollX);
                }

                SIMPLEUI_CORE::Vector2 o = {
                        Origin.x * RealSize.x + OriginOffset.x,
                        Origin.y * RealSize.y + OriginOffset.y
                };

                SIMPLEUI_CORE::Vector2 firstPoint = { sliderX, RealPos.y + RealSize.y - SliderSize * 0.6f };
                SIMPLEUI_CORE::Vector2 secondPoint = { sliderX + sliderWidth, firstPoint.y };
                SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(firstPoint, secondPoint, SliderSize, { SliderColor.r, SliderColor.g, SliderColor.b, (unsigned char)(SliderColor.a * (1 - SliderTransparency)) }, RealPos, o, RealRotation, SliderRoundness);
            }
        }
    }
}

void ScrollFrame::Update(bool posOrSizeChanged) {
    if (lastUpdateFrame == GetCurrentContext()->framesSinceStart) return;
    lastUpdateFrame = GetCurrentContext()->framesSinceStart;

    if (CanvasSize.x < 0) CanvasSize.x = 0; if (CanvasSize.y < 0) CanvasSize.y = 0;
    if (Direction != 'X' and Direction != 'Y' and Direction != 'B') {
        Direction = 'Y';
    }

    EventHandler();
    if (GetCurrentContext()->deletedObjectsByID[UniqueID]) return;

    if (lastVisible != Visible) {
        GetCurrentContext()->sceneDirty = true;
        lastVisible = Visible;
    }

    if (!Visible) {
        if (posOrSizeChanged or posOrSizeChangedResult or Rotation != lastRotation) updateWhenWillBeVisible = true;
        return;
    }

    if (posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation) {
        UpdateRealObject2Dsize();
        UpdateRealObject2Dposition();
        lastFrameUpdatedRealProps = GetCurrentContext()->framesSinceStart;

        for (Instance* obj : Children) {
            obj->SetSizePosUpdateFlag();
            UpdateSectors(obj);
        }
    }

    for (auto& [id, ptr] : childrenAddedInFrame) {
        if (GetCurrentContext()->deletedObjectsByID[id]) continue;
        SectorsAddChild(ptr);
    }

    for (auto& [id, ptr] : childrenRemovedInFrame) {
        SectorsRemoveChild(id);
    }

    SameUpdate();

    if (updateChildrenZIndex) {
        UpdateChildren(this);
    }

    float maxScrollX = std::max(0.0f, (float)(CanvasSize.x * RealSize.x + CanvasSizeOffset.x - RealSize.x));
    float maxScrollY = std::max(0.0f, (float)(CanvasSize.y * RealSize.y + CanvasSizeOffset.y - RealSize.y));

    CanvasPositionOffset.x = std::max(0.0f, (float)CanvasPositionOffset.x);
    CanvasPositionOffset.y = std::max(0.0f, (float)CanvasPositionOffset.y);
    CanvasPosition.x = std::max(0.0f, (float)CanvasPosition.x);
    CanvasPosition.y = std::max(0.0f, (float)CanvasPosition.y);

    float currentScrollX = (RealSize.x * CanvasPosition.x) + CanvasPositionOffset.x;
    if (currentScrollX > maxScrollX) {
        CanvasPosition.x = std::floor(maxScrollX / RealSize.x);
        CanvasPositionOffset.x = maxScrollX - (RealSize.x * CanvasPosition.x);
    }

    float currentScrollY = (RealSize.y * CanvasPosition.y) + CanvasPositionOffset.y;
    if (currentScrollY > maxScrollY) {
        CanvasPosition.y = std::floor(maxScrollY / RealSize.y);
        CanvasPositionOffset.y = maxScrollY - (RealSize.y * CanvasPosition.y);
    }

    if (ScrollEnabled) {
        SIMPLEUI_CORE::Vector2 WheelMove = {SIMPLEUI_CORE::GetMouseWheelMoveX(), SIMPLEUI_CORE::GetMouseWheelMoveY()};
        if (WheelMove.x != 0 or WheelMove.y != 0) {
            bool entered = false;

            bool enterAllowed = EECenterAllowed();

            if (Visible and ((GetCurrentContext()->HigherObject == this and GetCurrentContext()->PreviousHigherObject != this) or enterAllowed)) {
                entered = true;
            }

            bool IsXAble = IsKeyDown(KEY_LEFT_SHIFT);

            if (entered) {
                float dx = WheelMove.x;
                float dy = WheelMove.y;
                if (IsXAble and dx == 0 and Direction != 'Y') { dx = dy; dy = 0; }

                bool isY = dy != 0 and (Direction == 'Y' or Direction == 'B');
                bool isX = dx != 0 and (Direction == 'X' or Direction == 'B');

                if (isY) {
                    float currentY = (RealSize.y * CanvasPosition.y) + CanvasPositionOffset.y;
                    float totalStep = (RealSize.y * ScrollSpeed) + ScrollSpeedOffset;
                    float newTotalY = currentY - (dy * totalStep);

                    newTotalY = std::clamp(newTotalY, 0.0f, maxScrollY);

                    float newY1 = std::floor(newTotalY / RealSize.y);
                    float newY = newTotalY - (RealSize.y * newY1);

                    if (Animated) {
                        Animate::SafeAnimation::Create(this, &CanvasPositionOffset.y, 0.125f, newY);
                        Animate::SafeAnimation::Create(this, &CanvasPosition.y, 0.125f, newY1);
                    } else {
                        CanvasPositionOffset.y = newY;
                        CanvasPosition.y = newY1;
                    }
                }
                
                if (isX) {
                    float currentX = (RealSize.x * CanvasPosition.x) + CanvasPositionOffset.x;
                    float totalStep = (RealSize.x * ScrollSpeed) + ScrollSpeedOffset;
                    float newTotalX = currentX - (dx * totalStep);

                    newTotalX = std::clamp(newTotalX, 0.0f, maxScrollX);

                    float newX1 = std::floor(newTotalX / RealSize.x);
                    float newX = newTotalX - (RealSize.x * newX1);

                    if (Animated) {
                        Animate::SafeAnimation::Create(this, &CanvasPositionOffset.x, 0.125f, newX);
                        Animate::SafeAnimation::Create(this, &CanvasPosition.x, 0.125f, newX1);
                    } else {
                        CanvasPositionOffset.x = newX;
                        CanvasPosition.x = newX1;
                    }
                }
            }
        }
    }

    bool canvasPosChanged = lastCanvasPos.x == (CanvasPosition.x * RealSize.x + CanvasPositionOffset.x) and
        lastCanvasPos.y == (CanvasPosition.y * RealSize.y + CanvasPositionOffset.y);

    lastCanvasPos = { (CanvasPosition.x * RealSize.x + CanvasPositionOffset.x), (CanvasPosition.y * RealSize.y + CanvasPositionOffset.y) };

    Draw(posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or !canvasPosChanged);
}

ScrollFrame* ScrollFrame::Clone() const {
    ScrollFrame* i = new ScrollFrame(*this);
    i->UpdateAllVectorPointers();
    i->posOrSizeChangedResult = true;

    i->Grid.clear();
    i->SectorsOnObject.clear();
    i->Tick.clear();
    i->isTick.clear();
    i->sectorsOnView.clear();
    i->toUpdateSectors.clear();
    i->SectorRectOnObject.clear();
    i->lastFullSize.x = -123123;

    i->BasicCloneOperation(const_cast<ScrollFrame*>(this));

    return i;
}

ScrollFrame* ScrollFrame::New(Instance* parent) {
    ScrollFrame* i = new ScrollFrame(parent);
    return i;
}


SIMPLEUI_CORE::Vector2 GetCanvasRealPos(Object2D* obj) {
	if (obj->Class == SCROLLFRAME) {
		ScrollFrame* scra = static_cast<ScrollFrame*>(obj);
		return
		{
			scra->CanvasPosition.x * scra->RealSize.x + scra->CanvasPositionOffset.x,
			scra->CanvasPosition.y * scra->RealSize.y + scra->CanvasPositionOffset.y
		};
	}
	return { 0,0 };
}


//!////////////////////////////////////////////////////////////
//!                      TEXTLABEL PART                      //
//!////////////////////////////////////////////////////////////


void TextLabel::updateCharOffsets() {
    charOffsets.clear();
    for (int i = 0; i < Text.size();) {
        charOffsets.push_back(i);
        unsigned char c = Text[i];
        if (c < 0x80) i += 1;
        else if ((c & 0xE0) == 0xC0) i += 2;
        else if ((c & 0xF0) == 0xE0) i += 3;
        else if ((c & 0xF8) == 0xF0) i += 4;
        else i += 1;
    }
    charOffsets.push_back(Text.size());
}

void TextLabel::rebuildVisibleText() {
    updateCharOffsets();

    if (MaxVisibleSymbols > 0 and MaxVisibleSymbols < (int)charOffsets.size()) {
        if (MaxVisibleRight) {
            size_t idx = charOffsets[std::max(3, (int)(charOffsets.size() - MaxVisibleSymbols)) - 3];
            visibleText = "...";
            visibleText += Text.substr(idx);
        } else {
            size_t idx = charOffsets[std::max(3, MaxVisibleSymbols) - 3];
            visibleText = Text.substr(0, idx);
            visibleText += "...";
        }
    } else {
        visibleText = Text;
    }

    lastPerSymbol = UsePerSymbolColor;
    lastMaxVisible = MaxVisibleSymbols;
    lastMaxVisibleRight = MaxVisibleRight;
    rebuildVisible = false;
    refSize = MeasureTextEx(getFont(FontFaceIndex), visibleText.c_str(), MeasureRefFont, Spacing);
}

float TextLabel::rasterTarget() const {
    if (visibleText.empty() or RealSize.x <= 0.0f or RealSize.y <= 0.0f) return 0.0f;
    if (refSize.x <= 0.0f or refSize.y <= 0.0f) return 0.0f;
    float fit = MeasureRefFont * std::min(RealSize.x / refSize.x, RealSize.y / refSize.y);
    if (TextSize > 0) fit = std::min(fit, (float)TextSize);
    return std::clamp(std::floor(fit), (Textured ? MinRasterFont : 1), (Textured ? MaxRasterFont : 1024));
}

void TextLabel::updateLayout() {
    if (rasterFont <= 0.0f or textSizeOnTexture.x <= 0.0f or textSizeOnTexture.y <= 0.0f) {
        whereDrawText = {};
        currentScale = 1.0f;
        return;
    }

    if (Textured) {
        float scale = std::min(RealSize.x / textSizeOnTexture.x, RealSize.y / textSizeOnTexture.y);
        if (TextSize > 0) scale = std::min(scale, TextSize / rasterFont);
        currentScale = scale;

        SIMPLEUI_CORE::Vector2 f = GetTextOffset(TextAnchor);
        float w = textSizeOnTexture.x * scale;
        float h = textSizeOnTexture.y * scale;
        whereDrawText = { (RealSize.x - w) * f.x, (RealSize.y - h) * f.y, w, h };
    } else {
        SIMPLEUI_CORE::Vector3 f = GetTextCFrame(Text.c_str(), getFont(FontFaceIndex), {RealPos.x, RealPos.y, RealSize.x, RealSize.y}, TextAnchor, TextSize, Spacing);
        targetSize = f.z;
        whereDrawText = { f.x, f.y };
    }
}

void TextLabel::updateTexture() {
    rasterFont = rasterTarget();
    if (rasterFont <= 0.0f) {
        textSizeOnTexture = {};
        return;
    }
    textSizeOnTexture = MeasureTextEx(getFont(FontFaceIndex), visibleText.c_str(), rasterFont, Spacing);

    bool noTexture = cachedText.id == 0 or !cachedText.currentAtlas;
    bool tooSmall = textSizeOnTexture.x > maxTextureSize.x or textSizeOnTexture.y > maxTextureSize.y;
    bool tooBig = textSizeOnTexture.x * TextTextureUpdateAspect * 2.0f < maxTextureSize.x and textSizeOnTexture.y * TextTextureUpdateAspect * 2.0f < maxTextureSize.y;

    if (noTexture or tooSmall or tooBig) {
        if (cachedText.id != 0) {
            UnloadTextureFromAtlas(cachedText);
            cachedText = {};
        }
        maxTextureSize = {};

        if (Text.size()) {
            float w = std::ceil(textSizeOnTexture.x * TextTextureUpdateAspect);
            float h = std::ceil(textSizeOnTexture.y * TextTextureUpdateAspect);
            cachedText = LoadRenderTextureOnAtlas(w, h, false);
            if (cachedText.id == 0 or !cachedText.currentAtlas) {
                allocFailed = true;
            } else {
                maxTextureSize = { w, h };
            }
        }
    }

    if (BeginAtlasDraw(cachedText)) {
        SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), { 0.0f, 0.0f }, rasterFont, Spacing, { 255, 255, 255, 255 }, ((GlyphsColor.empty() or !UsePerSymbolColor ? nullptr : &GlyphsColor)));
        EndAtlasDraw(cachedText);
    }
}

TextLabel::TextLabel(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; };
TextLabel::TextLabel(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; }
TextLabel::~TextLabel() {
    if (cachedText.id != 0) {
        UnloadTextureFromAtlas(cachedText);
    }
}

void TextLabel::SetPerSymbolColor(const std::vector<SIMPLEUI_CORE::Color>& c) { // Set different color for every symbol.
    GlyphsColor = c;
    if (Textured) {
        rebuildVisible = true;
    }
}

void TextLabel::ClearPerSymbolColor() {
    GlyphsColor.clear();
    if (Textured) {
        rebuildVisible = true;
    }
}

void TextLabel::Draw() {
    if (Visible) {
        Object2D::Draw();

        SIMPLEUI_CORE::Rectangle b = GetRotatedBounds();
        if (b.x + b.width + BorderThickness < 0
            or b.x - BorderThickness > GetCurrentContext()->winWidth
            or b.y + b.height + BorderThickness < 0
            or b.y - BorderThickness > GetCurrentContext()->winHeight) {
            return;
        }

        if (!Textured) {
            textSizeOnTexture = refSize;
        }

        SIMPLEUI_CORE::Vector2 o = {
            Origin.x * RealSize.x + OriginOffset.x,
            Origin.y * RealSize.y + OriginOffset.y
        };

        bool dirty = Text.isChanged() or FontFace.isChanged();

        if (FontFace.isChanged()) {
            FontFaceIndex = getFontIndex(FontFace);
        }

        Text.restate();
        FontFace.restate();

        bool spacingDirty = lastSpacing != Spacing;
        lastSpacing = Spacing;

        if (Textured) {
            updateLayout();
        }

        if (dirty) {
            rebuildVisible = true;
            allocFailed = false;
        }

        if (lastMaxVisible != MaxVisibleSymbols or lastMaxVisibleRight != MaxVisibleRight or spacingDirty or (Textured and lastTextured != Textured) or lastPerSymbol != UsePerSymbolColor) {
            rebuildVisible = true;
        }

        #ifdef SIMPLEUI_MOBILE
            if (GPUdeadTexturedObjects) {
                cachedText.id = 0;
                GPUdeadTexturedObjects = false;
            }
        #endif

        if (Textured) {
            if (allocFailed and rasterTarget() != rasterFont) allocFailed = false;

            bool hasTexture = cachedText.id != 0 and cachedText.currentAtlas;
            bool needRaster = rebuildVisible;
            if (!needRaster and !hasTexture and !allocFailed and Text.size() and rasterTarget() > 0.0f) needRaster = true;
            if (!needRaster and hasTexture and rasterFont > 0.0f and (currentScale > TextTextureUpdateAspect or currentScale < 0.5f) and rasterTarget() != rasterFont) needRaster = true;

            if (needRaster) {
                if (rebuildVisible) rebuildVisibleText();
                updateTexture();
            }

            if (rasterFont > 1 and cachedText.id != 0) {
                SIMPLEUI_CORE::Rectangle sourceRec = { 0.0f, 0.0f, textSizeOnTexture.x, textSizeOnTexture.y };
                SIMPLEUI_CORE::Rectangle destRec = { std::floorf(RealPos.x + whereDrawText.x), std::floorf(RealPos.y + whereDrawText.y), whereDrawText.width, whereDrawText.height };

                SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(cachedText, RealPos, RealSize, sourceRec, destRec, o, RealRotation, { TextColor.r, TextColor.g, TextColor.b, (unsigned char)(TextColor.a * (1 - TextTransparency)) }, (RoundText ? Roundness : 0));
            } else {
                rebuildVisible = true;
            }
        } else {
            if (rebuildVisible or rasterFont < 1) rebuildVisibleText();

            if (spacingDirty or dirty or lastAnchor != TextAnchor or lastSize.x != RealSize.x or lastSize.y != RealSize.y or targetSize < 1) {
                lastSize = RealSize;
                lastAnchor = TextAnchor;
                
                updateLayout();
            }

            rasterFont = rasterTarget();
            data.Origin = o;
            data.Rotation = RealRotation;
            data.RealPos = RealPos;
            data.RealSize = RealSize;
            data.Roundness = Roundness;

            SIMPLEUI_CORE::Rectangle destRec = { std::floorf(RealPos.x + whereDrawText.x), std::floorf(RealPos.y + whereDrawText.y), whereDrawText.width, whereDrawText.height };
            if (targetSize > 1) {
                SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), { destRec.x, destRec.y }, targetSize, Spacing, TextColor, (GlyphsColor.empty() or !UsePerSymbolColor ? nullptr : &GlyphsColor), &data);
            }
        }

        lastTextured = Textured;
    }
}

TextLabel* TextLabel::Clone() const {
    TextLabel* i = new TextLabel(*this);
    i->UpdateAllVectorPointers();
    i->posOrSizeChangedResult = true;

    i->BasicCloneOperation(const_cast<TextLabel*>(this));

    i->cachedText = {};
    i->maxTextureSize = {};
    i->rebuildVisible = true;
    i->allocFailed = false;
    i->textSizeOnTexture={0,0};

    return i;
}

TextLabel* TextLabel::New(Instance* parent) {
    TextLabel* i = new TextLabel(parent);
    return i;
}


//!////////////////////////////////////////////////////////////
//!                      TEXTBOX PART                        //
//!////////////////////////////////////////////////////////////


void TextBox::rebuildLineStarts() {
    lineStarts.clear();
    lineStarts.push_back(0);
    for (int i = 0; i + 1 < (int)charOffsets.size(); i++) {
        if (Text[charOffsets[i]] == '\n') lineStarts.push_back(i + 1);
    }
    cursorLineCacheIdx = -1;
}

void TextBox::updateCursorLine() {
    if (cursorLineCacheIdx == CursorIndex) return;
    if (lineStarts.empty()) rebuildLineStarts();
    auto it = std::upper_bound(lineStarts.begin(), lineStarts.end(), CursorIndex);
    cursorLine = (int)(it - lineStarts.begin()) - 1;
    cursorLineStartIdx = lineStarts[cursorLine];
    cursorLineCacheIdx = CursorIndex;
}

void TextBox::updateCharOffsets() {
    charOffsets = SUI_ClusterOffsets(Text);
    rebuildLineStarts();
}

void TextBox::patchOffsets(int bytePos, int removedBytes, int insertedBytes) {
    int delta = insertedBytes - removedBytes;

    size_t lo = std::lower_bound(charOffsets.begin(), charOffsets.end(), bytePos) - charOffsets.begin();
    size_t a = lo > 4 ? lo - 4 : 0;

    size_t hi = std::lower_bound(charOffsets.begin(), charOffsets.end(), bytePos + removedBytes) - charOffsets.begin();
    size_t b = std::min(charOffsets.size() - 1, hi + 4);

    int byteA = charOffsets[a];
    int byteB = charOffsets[b] + delta;

    std::string window = Text.substr(byteA, byteB - byteA);
    std::vector<int> local = SUI_ClusterOffsets(window);
    local.pop_back();

    int localN = (int)local.size();
    int cdelta = localN - (int)(b - a);

    std::vector<int> fresh;
    for (int j = 0; j < localN; j++) {
        if (Text[byteA + local[j]] == '\n') fresh.push_back((int)a + j + 1);
    }

    auto first = std::upper_bound(lineStarts.begin(), lineStarts.end(), (int)a);
    auto last = std::upper_bound(lineStarts.begin(), lineStarts.end(), (int)b);
    for (auto p = last; p != lineStarts.end(); ++p) *p += cdelta;
    auto pos = lineStarts.erase(first, last);
    lineStarts.insert(pos, fresh.begin(), fresh.end());

    std::vector<int> merged;
    merged.reserve(charOffsets.size() + local.size());
    merged.insert(merged.end(), charOffsets.begin(), charOffsets.begin() + a);
    for (int v : local) merged.push_back(byteA + v);
    for (size_t i = b; i < charOffsets.size(); i++) merged.push_back(charOffsets[i] + delta);
    charOffsets.swap(merged);

    cursorLineCacheIdx = -1;
}

void TextBox::editText(int bytePos, int removed, const std::string& ins) {
    std::string t = Text;
    t.replace(bytePos, removed, ins);
    Text = t;
    patchOffsets(bytePos, removed, (int)ins.size());
    offsetsValid = true;
}

std::vector<int> TextBox::getCharOffsets(const std::string& text) {
    return SUI_ClusterOffsets(text);
}

int TextBox::cursorFromByte(int byte) const {
    auto it = std::lower_bound(charOffsets.begin(), charOffsets.end(), byte);
    return static_cast<int>(it - charOffsets.begin());
}

void TextBox::updateTextParams() {
    if (Type != TextBoxType::TEXTBOX_RESIZING) {
        textParams.y = 0;
        textParams.x = 0;
        textParams.z = GetTextCFrame("|", getFont(FontFaceIndex), { RealPos.x, RealPos.y, RealSize.x, RealSize.y }, TextAnchor, TextSize, Spacing).z;
    } else {
        textParams = GetTextCFrame(visibleText.c_str(), getFont(FontFaceIndex), { RealPos.x, RealPos.y, RealSize.x, RealSize.y }, TextAnchor, TextSize, Spacing);
    }

    cachedLineH = MeasureTextEx(getFont(FontFaceIndex), "|", textParams.z, Spacing).y;
    if (cachedLineH <= 0.0f) cachedLineH = textParams.z;
}

void TextBox::updateVisible() {
    if (Text != "") {
        lines = 1;

        if (HideText == '\0') {
            visibleText = Text;
        } else {
            visibleText.resize(charOffsets.size() - 1);
            memset(visibleText.data(), HideText, charOffsets.size() - 1);
        }

        for (char c : visibleText) {
            if (c == '\n') lines++;
        }
    } else {
        visibleText = PlaceholderText;
        lines = 1;
    }
}

void TextBox::updateTexture() {
    float reqX = (Type != TextBoxType::TEXTBOX_RESIZING) ? std::max(newSize.x, RealSize.x) : newSize.x;
    float reqY = (Type != TextBoxType::TEXTBOX_RESIZING) ? std::max(newSize.y, RealSize.y) : newSize.y;

    if (lastNewSize.x < reqX or lastNewSize.y < reqY or !cachedText.currentAtlas) {
        if (cachedText.id != 0) {
            UnloadTextureFromAtlas(cachedText);
        }
        cachedText = LoadRenderTextureOnAtlas(reqX * TextTextureUpdateAspect, reqY * TextTextureUpdateAspect, false);
        lastNewSize = SIMPLEUI_CORE::Vector2{ reqX * TextTextureUpdateAspect, reqY * TextTextureUpdateAspect };
    }

    if (!cachedText.currentAtlas) {
        SUI_LOG(SIMPLEUI_LOG::Error, "Atlas was nullptr");
        return;
    }

    if (BeginAtlasDraw(cachedText)) {
        if (visibleText != "") {
            SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), { 0.0f, 0.0f }, textParams.z, Spacing, { 255, 255, 255, 255 }, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr));
        } else if (CursorIndex == -1 or GetCurrentContext()->FocusedTextBox != this) {
            SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), PlaceholderText.c_str(), { 0.0f, 0.0f }, textParams.z, Spacing, { 255, 255, 255, 255 }, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr));
        }
        EndAtlasDraw(cachedText);
    }
}

void TextBox::updateViewportPosition() {
    bool changed = lastViewCursor != CursorIndex
        or lastViewFont != textParams.z
        or lastViewSize.x != RealSize.x
        or lastViewSize.y != RealSize.y
        or Text.isChanged()
        or FontFace.isChanged();
    if (!changed) return;

    if (lastViewFont > 0.0f and textParams.z > 0.0f and lastViewFont != textParams.z) {
        float k = textParams.z / lastViewFont;
        ViewportPosition.x *= k;
        ViewportPosition.y *= k;
    }

    lastViewCursor = CursorIndex;
    lastViewFont = textParams.z;
    lastViewSize = RealSize;

    bool calcX = (Type == TextBoxType::TEXTBOX_VIEWPORTED_X or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY);
    bool calcY = (Type == TextBoxType::TEXTBOX_VIEWPORTED_Y or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY);

    if (Text.empty() or charOffsets.empty()) {
        ViewportPosition = { 0.0f, 0.0f };
        return;
    }

    if (CursorIndex >= 0) {
        int idx = std::min(CursorIndex, (int)charOffsets.size() - 1);
        if (lineStarts.empty()) rebuildLineStarts();
        int line = static_cast<int>(std::upper_bound(lineStarts.begin(), lineStarts.end(), idx) - lineStarts.begin()) - 1;
        int s = charOffsets[lineStarts[line]];

        std::string beforeOnLine = Text.substr(s, charOffsets[idx] - s);
        float cx = MeasureTextEx(getFont(FontFaceIndex), beforeOnLine.c_str(), textParams.z, Spacing).x;
        float lineH = cachedLineH > 0.0f ? cachedLineH : textParams.z;
        float cy = line * lineH;

        if (calcX) {
            if (cx - ViewportPosition.x > RealSize.x) ViewportPosition.x = cx - RealSize.x;
            else if (cx < ViewportPosition.x) ViewportPosition.x = cx;
        }

        if (calcY) {
            if (cy + lineH - ViewportPosition.y > RealSize.y) ViewportPosition.y = cy + lineH - RealSize.y;
            else if (cy < ViewportPosition.y) ViewportPosition.y = cy;
        }
    }
    
    SIMPLEUI_CORE::Vector2 full = MeasureTextEx(getFont(FontFaceIndex), Text.c_str(), textParams.z, Spacing);
    ViewportPosition.x = calcX ? std::clamp<float>(ViewportPosition.x, 0.0f, std::max(0.0f, full.x - RealSize.x)) : 0.0f;
    ViewportPosition.y = calcY ? std::clamp<float>(ViewportPosition.y, 0.0f, std::max(0.0f, full.y - RealSize.y)) : 0.0f;
}

bool TextBox::clipSegmentToRect(SIMPLEUI_CORE::Vector2& a, SIMPLEUI_CORE::Vector2& b, float minX, float minY, float maxX, float maxY) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float t0 = 0.0f;
    float t1 = 1.0f;

    auto clip = [&](float p, float q) {
        if (p == 0.0f) return q >= 0.0f;
        float r = q / p;
        if (p < 0.0f) {
            if (r > t1) return false;
            if (r > t0) t0 = r;
        } else {
            if (r < t0) return false;
            if (r < t1) t1 = r;
        }
        return true;
    };

    if (!clip(-dx, a.x - minX) or !clip(dx, maxX - a.x) or !clip(-dy, a.y - minY) or !clip(dy, maxY - a.y)) return false;

    SIMPLEUI_CORE::Vector2 na = { a.x + t0 * dx, a.y + t0 * dy };
    SIMPLEUI_CORE::Vector2 nb = { a.x + t1 * dx, a.y + t1 * dy };
    a = na;
    b = nb;
    return true;
}

std::string TextBox::normalizeLine(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == '\r') {
            if (i + 1 < s.size() and s[i + 1] == '\n') i++;
            out.push_back('\n');
            i++;
        } else if (c == '\t') {
            out.append("    ");
            i++;
        } else if (c == 0x0B or c == 0x0C) {
            out.push_back('\n');
            i++;
        } else if (c == 0xC2 and i + 1 < s.size() and static_cast<unsigned char>(s[i + 1]) == 0x85) {
            out.push_back('\n');
            i += 2;
        } else if (c == 0xE2 and i + 2 < s.size() and static_cast<unsigned char>(s[i + 1]) == 0x80 and
                (static_cast<unsigned char>(s[i + 2]) == 0xA8 or static_cast<unsigned char>(s[i + 2]) == 0xA9)) {
            out.push_back('\n');
            i += 3;
        } else {
            out.push_back(s[i]);
            i++;
        }
    }
    return out;
}

TextBox::TextBox(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; Active = true; }
TextBox::TextBox(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; Active = true; }
TextBox::~TextBox() {
    if (cachedText.id != 0) {
        UnloadTextureFromAtlas(cachedText);
    }
}

void TextBox::SetPerSymbolColor(const std::vector<SIMPLEUI_CORE::Color>& c) {
    GlyphsColor = c;
    changedGlyphs = true;
}

void TextBox::ClearPerSymbolColor() {
    GlyphsColor.clear();
    changedGlyphs = true;
}

void TextBox::Draw() {
    if (!Visible) return;

    Object2D::Draw();

    SIMPLEUI_CORE::Rectangle b = GetRotatedBounds();
    if (b.x + b.width + BorderThickness < 0
        or b.x - BorderThickness > GetCurrentContext()->winWidth
        or b.y + b.height + BorderThickness < 0
        or b.y - BorderThickness > GetCurrentContext()->winHeight) {
        return;
    }

    bool updateCondition1 = PlaceholderText.isChanged() or FontFace.isChanged() or Text.isChanged();
    bool updateCondition2 = lastTextured != Textured
    or lastType != Type
    or (Textured and cachedText.id == 0)
    or lastHideText != HideText
    or lastParams.z != textParams.z
    or ((GetCurrentContext()->FocusedTextBox == this and lastFocused != this) or (lastFocused == this and GetCurrentContext()->FocusedTextBox != this));

    lastFocused = GetCurrentContext()->FocusedTextBox;

    if (FontFace.isChanged()) {
        FontFaceIndex = getFontIndex(FontFace);
    }

    if (Text.isChanged()) {
        if (offsetsValid) offsetsValid = false;
        else updateCharOffsets();
        int maxIndex = static_cast<int>(charOffsets.size()) - 1;
        if (CursorIndex > maxIndex) CursorIndex = maxIndex;
    }

    Text.restate();
    FontFace.restate();
    PlaceholderText.restate();
    lastTextured = Textured;

    if (updateCondition1 or updateCondition2 or lastPerSymbol != UsePerSymbolColor or changedGlyphs or lastRealSize.x != RealSize.x or lastRealSize.y != RealSize.y) {
        updateVisible();
        updateTextParams();

        if (Textured) {
            if (Text == "") {
                newSize = MeasureTextEx(getFont(FontFaceIndex), PlaceholderText.c_str(), textParams.z, Spacing);
            } else {
                newSize = MeasureTextEx(getFont(FontFaceIndex), Text.c_str(), textParams.z, Spacing);
            }

            updateTexture();
        } else {
            if (cachedText.id and cachedText.currentAtlas) {
                UnloadTextureFromAtlas(cachedText);
            }
        }
    }

    updateViewportPosition();

    lastParams = textParams;
    lastRealSize = RealSize;
    lastHideText = HideText;
    lastType = Type;
    changedGlyphs = false;
    lastPerSymbol = UsePerSymbolColor;

    float viewX = (Type == TextBoxType::TEXTBOX_VIEWPORTED_X or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.x : 0.0f;
    float viewY = (Type == TextBoxType::TEXTBOX_VIEWPORTED_Y or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.y : 0.0f;

    SIMPLEUI_CORE::Vector2 o = {
        Origin.x * RealSize.x + OriginOffset.x,
        Origin.y * RealSize.y + OriginOffset.y
    };

    #ifdef SIMPLEUI_MOBILE
        if (GPUdeadTexturedObjects) {
            cachedText.id = 0;
            GPUdeadTexturedObjects = false;
        }
    #endif

    if (Textured) {
        if (cachedText.id != 0 and !(Text.empty() and GetCurrentContext()->FocusedTextBox == this)) {
            SIMPLEUI_CORE::Vector2 sizeToDraw = (Type != TextBoxType::TEXTBOX_RESIZING) ? RealSize : newSize;

            SIMPLEUI_CORE::Rectangle sourceRec = {
                std::floorf(viewX),
                std::floorf(viewY),
                std::floorf(sizeToDraw.x),
                std::floorf(sizeToDraw.y)
            };

            SIMPLEUI_CORE::Rectangle destRec = { std::floorf(RealPos.x + textParams.x), std::floorf(RealPos.y + textParams.y), std::floorf(sizeToDraw.x), std::floorf(sizeToDraw.y) };

            SIMPLEUI_CORE::Color clr;
            if (Text == "") {
                clr = { PlaceholderTextColor.r, PlaceholderTextColor.g, PlaceholderTextColor.b, (unsigned char)(PlaceholderTextColor.a * (1 - TextTransparency)) };
            } else {
                clr = { TextColor.r, TextColor.g, TextColor.b, (unsigned char)(TextColor.a * (1 - TextTransparency)) };
            }

            SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(cachedText, RealPos, RealSize, sourceRec, destRec, o, RealRotation, clr, 0);
        }
    } else if (textParams.z > 1 and !(Text.empty() and GetCurrentContext()->FocusedTextBox == this)) {
        data.Origin = o;
        data.Rotation = RealRotation;
        data.RealPos = RealPos;
        data.RealSize = RealSize;
        data.Roundness = Roundness;

        SIMPLEUI_CORE::Vector2 destPos = RealPos;
        destPos.x += textParams.x; destPos.y += textParams.y;
        destPos.x -= viewX; destPos.y -= viewY;

        if (visibleText != "") {
            SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), destPos, textParams.z, Spacing, TextColor, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr), &data);
        } else if (CursorIndex == -1 or GetCurrentContext()->FocusedTextBox != this) {
            SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), PlaceholderText.c_str(), destPos, textParams.z, Spacing, TextColor, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr), &data);
        }
    }

    float clipMinX = RealPos.x + CursorSize * 0;
    float clipMaxX = RealPos.x + RealSize.x - CursorSize * 0;
    float clipMinY = RealPos.y;
    float clipMaxY = RealPos.y + RealSize.y;

    if (Text.empty()) {
        if (CursorVisible and GetCurrentContext()->FocusedTextBox == this) {
            if (textParams.z > 1) {
                float sizeY = MeasureTextEx(getFont(FontFaceIndex), "|", textParams.z, Spacing).y;

                SIMPLEUI_CORE::Vector2 a = { RealPos.x + (Type == TEXTBOX_RESIZING ? GetTextOffset(TextAnchor).x : 0) * RealSize.x - viewX + 1, RealPos.y + textParams.y - viewY };
                SIMPLEUI_CORE::Vector2 b = { a.x, a.y + sizeY };

                if (clipSegmentToRect(a, b, clipMinX, clipMinY, clipMaxX, clipMaxY)) {
                    SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(a, b, CursorSize, CursorColor, RealPos, o, RealRotation, CursorRoundness);
                }
            }
        }
    }

    if (CursorIndex >= 0 and CursorVisible and !Text.empty() and textParams.z > 1) {
        updateCursorLine();
        int currentLine = cursorLine;
        int startIndex = cursorLineStartIdx;

        int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
        int start = charOffsets[startIndex];

        std::string before;
        if (HideText != '\0') before.assign(CursorIndex - startIndex, HideText);
        else before = Text.substr(start, bytePos - start);

        float lineH = cachedLineH > 0.0f ? cachedLineH : textParams.z;
        SIMPLEUI_CORE::Vector2 size = { 0, lineH };
        if (!before.empty()) size.x = MeasureTextEx(getFont(FontFaceIndex), before.c_str(), textParams.z, Spacing).x;

        float yOffset = currentLine * lineH;

        SIMPLEUI_CORE::Vector2 a = { RealPos.x + textParams.x + size.x - viewX, RealPos.y + textParams.y + yOffset - viewY };
        SIMPLEUI_CORE::Vector2 b = { a.x, a.y + size.y };

        if (clipSegmentToRect(a, b, clipMinX, clipMinY, clipMaxX, clipMaxY)) {
            SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(a, b, CursorSize, CursorColor, RealPos, o, RealRotation, CursorRoundness);
        }
    }
}

void TextBox::InputHandler() {
    if (GetCurrentContext()->FocusedTextBox == this and deleteText and ClearOnClick) {
        Text = "";
        CursorIndex = 0;
        deleteText = false;
        updateCharOffsets();
    }

    CursorTime += GetCurrentContext()->DeltaTime;
    if (CursorTime >= CursorCooldown) { CursorVisible = !CursorVisible; CursorTime = 0.0f; }

    /* ⬇️ Mouse Inputs ⬇️ */

    if (IsMouseButtonPressed(MOUSE_LEFT) and CanClick) {
        if (PointInObject(GetCurrentContext()->mousePosition) and GetCurrentContext()->FocusedTextBox != this and GetCurrentContext()->HigherObject == this and ClearOnClick) {
            Text = "";
        }
        if (GetCurrentContext()->HigherObject != this and GetCurrentContext()->HigherObject) {
            if (GetCurrentContext()->HigherObject->Class == TEXTBOX) {
                GetCurrentContext()->FocusedTextBox = static_cast<TextBox*>(GetCurrentContext()->HigherObject);
            } else {
                GetCurrentContext()->FocusedTextBox = nullptr;
            }
        } else if (not GetCurrentContext()->HigherObject) {
            GetCurrentContext()->FocusedTextBox = nullptr;
        } else if (PointInObject(GetCurrentContext()->mousePosition) and GetCurrentContext()->HigherObject == this) {
            CursorTime = 0.0f;
            CursorVisible = true;
            GetCurrentContext()->FocusedTextBox = this;

            std::string text = "";
            if (HideText != '\0') {
                for (int i = 0; i < charOffsets.size(); i++) {
                    text += HideText;
                }
            } else {
                text = !Text;
            }

            //updateTextParams();
            std::string textBeforeCursor = "";
            if (HideText != '\0') {
                for (int i = 0; i < Text.size(); i++) {
                    textBeforeCursor += HideText;
                }
            } else {
                textBeforeCursor = !Text;
            }

            float viewX = (Type == TextBoxType::TEXTBOX_VIEWPORTED_X or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.x : 0.0f;
            float viewY = (Type == TextBoxType::TEXTBOX_VIEWPORTED_Y or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.y : 0.0f;

            SIMPLEUI_CORE::Vector2 o = {
                Origin.x * RealSize.x + OriginOffset.x,
                Origin.y * RealSize.y + OriginOffset.y
            };

            float rad = -RealRotation * DEG2RAD;
            float cs = cosf(rad);
            float sn = sinf(rad);
            float px = RealPos.x + o.x;
            float py = RealPos.y + o.y;
            float mdx = GetCurrentContext()->mousePosition.x - px;
            float mdy = GetCurrentContext()->mousePosition.y - py;
            SIMPLEUI_CORE::Vector2 localMouse = { px + mdx * cs - mdy * sn, py + mdx * sn + mdy * cs };

            float textStartX = RealPos.x + textParams.x;
            float textStartY = RealPos.y + textParams.y;
            float clickX = localMouse.x - textStartX + viewX;
            float clickY = localMouse.y - textStartY + viewY;

            float singleH = MeasureTextEx(getFont(FontFaceIndex), "|", textParams.z, Spacing).y;
            float lineStep = MeasureTextEx(getFont(FontFaceIndex), "|\n|", textParams.z, Spacing).y - singleH;
            if (lineStep <= 0.0f) lineStep = textParams.z;

            int totalLines = 1;
            for (int i = 0; i < (int)charOffsets.size(); i++) {
                if (Text[charOffsets[i]] == '\n') totalLines++;
            }

            int currentLine = std::clamp((int)std::floor(clickY / lineStep), 0, totalLines - 1) + 1;

            CursorIndex = 0;

            if (!Text.empty() and !charOffsets.empty()) {
                int startIdx = 0;
                int currentL = 1;

                for (int i = 0; i < (int)charOffsets.size(); i++) {
                    if (currentL == currentLine) {
                        startIdx = i;
                        break;
                    }
                    if (Text[charOffsets[i]] == '\n') {
                        currentL++;
                    }
                }

                if (currentL == currentLine) {
                    int endIdx = startIdx;
                    while (endIdx < (int)charOffsets.size() and Text[charOffsets[endIdx]] != '\n' and Text[charOffsets[endIdx]] != '\0') {
                        endIdx++;
                    }

                    int byteStart = charOffsets[startIdx];
                    //int byteEnd = (endIdx < (int)charOffsets.size()) ? charOffsets[endIdx] : Text.size();

                    CursorIndex = endIdx;

                    for (int i = startIdx; i <= endIdx; i++) {
                        int currentByte = (i < (int)charOffsets.size()) ? charOffsets[i] : Text.size();
                        float widthCurr = MeasureTextEx(getFont(FontFaceIndex), Text.substr(byteStart, currentByte - byteStart).c_str(), textParams.z, Spacing).x;

                        int prevByte = (i > startIdx) ? charOffsets[i - 1] : byteStart;
                        float widthPrev = (i > startIdx) ? MeasureTextEx(getFont(FontFaceIndex), Text.substr(byteStart, prevByte - byteStart).c_str(), textParams.z, Spacing).x : 0.0f;

                        if (clickX < (widthPrev + widthCurr) / 2.0) {
                            CursorIndex = (i > startIdx) ? i - 1 : startIdx;
                            break;
                        }
                    }
                } else if (currentLine > currentL) {
                    CursorIndex = charOffsets.size() - 1;
                }
            }
        }
    }

    if (Type != TextBoxType::TEXTBOX_RESIZING) {
        if (VPScrollEnabled) {
            SIMPLEUI_CORE::Vector2 WheelMove = {SIMPLEUI_CORE::GetMouseWheelMoveX(), SIMPLEUI_CORE::GetMouseWheelMoveY()};
            if (WheelMove.x != 0 or WheelMove.y != 0) {
                bool entered = false;

                bool enterAllowed = EECenterAllowed();

                if (Visible and ((GetCurrentContext()->HigherObject == this and GetCurrentContext()->PreviousHigherObject != this) or enterAllowed)) {
                    entered = true;
                }

                bool IsXAble = IsKeyDown(KEY_LEFT_SHIFT);

                if (entered) {
                    float dx = WheelMove.x;
                    float dy = WheelMove.y;
                    if (IsXAble and dx == 0 and VPDirection != 'Y') { dx = dy; dy = 0; }

                    bool isY = dy != 0 and (VPDirection == 'Y' or VPDirection == 'B');
                    bool isX = dx != 0 and (VPDirection == 'X' or VPDirection == 'B');

                    SIMPLEUI_CORE::Vector2 full = MeasureTextEx(getFont(FontFaceIndex), Text.c_str(), textParams.z, Spacing);

                    float maxScrollX = std::max(0.0f, full.x - RealSize.x);
                    float maxScrollY = std::max(0.0f, full.y - RealSize.y);

                    if (isY) {
                        float currentY = ViewportPosition.y;
                        float totalStep = (VPScrollSpeed >= 0 ? VPScrollSpeed : TextSize);
                        float newTotalY = currentY - (dy * totalStep);

                        newTotalY = std::clamp(newTotalY, 0.0f, maxScrollY);

                        if (VPAnimated) {
                            Animate::SafeAnimation::Create(this, &ViewportPosition.y, 0.125f, newTotalY);
                        } else {
                            ViewportPosition.y = newTotalY;
                        }
                    }
                    
                    if (isX) {
                        float currentX = ViewportPosition.x;
                        float totalStep = (VPScrollSpeed >= 0 ? VPScrollSpeed : TextSize);
                        float newTotalX = currentX - (dx * totalStep);

                        newTotalX = std::clamp(newTotalX, 0.0f, maxScrollX);

                        if (VPAnimated) {
                            Animate::SafeAnimation::Create(this, &ViewportPosition.x, 0.125f, newTotalX);
                        } else {
                            ViewportPosition.x = newTotalX;
                        }
                    }
                }
            }
        }
    }

    /* ⬇️ Keyboard Inputs ⬇️ */

    if (GetCurrentContext()->FocusedTextBox == this and Visible and CanType) {
        if (MaxSymbols >= charOffsets.size() - 1 or MaxSymbols < 0) {
            int symbolsLeft = (MaxSymbols < 0 ? MaxSymbolsCap : MaxSymbols) - static_cast<int>(charOffsets.size()) + 1;
            int addedSymbols = 0;
            std::string buf;

            int key = SIMPLEUI_CORE::GetCharPressed();
            while (key > 0) {
                if (symbolsLeft > 0 or MaxSymbols < 0) {
                    int bytes = 0;
                    const char* utf8 = SIMPLEUI_CORE::CodepointToUTF8(key, &bytes);
                    if (utf8 and bytes > 0) {
                        std::string_view utf8View(utf8, bytes);

                        bool allowed = (AllowedSymbols.size() ? AllowedSymbols.find(utf8View) != std::string::npos : true);
                        bool disallowed = (DisallowedSymbols.size() ? DisallowedSymbols.find(utf8View) != std::string::npos : false);

                        if (allowed and not disallowed) {
                            symbolsLeft--;
                            addedSymbols++;
                            buf.append(utf8, bytes);
                        }
                    }
                }
                key = SIMPLEUI_CORE::GetCharPressed();
            }

            if (addedSymbols > 0) {
                int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
                editText(bytePos, 0, buf);
                CursorIndex = cursorFromByte(bytePos + (int)buf.size());
                CursorVisible = true; CursorTime = 0.0f;
            }
        }
    }

    if (GetCurrentContext()->FocusedTextBox == this and Visible and CanType) {
        if (IsKeyPressed(KEY_BACKSPACE) or IsKeyRepeated(KEY_BACKSPACE)) {
            if (IsKeyDown(KEY_LEFT_CONTROL)) {
                if (CursorIndex > 0) {
                    int start = CursorIndex;
                    while (start > 0) {
                        unsigned char c = Text[charOffsets[start - 1]];

                        if (c != ' ')
                            break;

                        start--;
                    }

                    if (start > 0) {
                        unsigned char c = Text[charOffsets[start - 1]];

                        if (c == '.' or c == ',' or c == ':' or
                            c == ';' or c == '?' or c == '!' or
                            c == '/' or c == '\\' or c == '\'' or
                            c == '\"' or c == '\n') {
                            start--;
                        } else {
                            while (start > 0) {
                                c = Text[charOffsets[start - 1]];

                                if (c == ' ' or c == '.' or c == ',' or
                                    c == ':' or c == ';' or c == '?' or
                                    c == '!' or c == '/' or c == '\\' or
                                    c == '\'' or c == '\"' or c == '\n')
                                {
                                    break;
                                }

                                start--;
                            }
                        }
                    }

                    int a = charOffsets[start];
                    int b = charOffsets[CursorIndex];
                    editText(a, b - a, "");
                    CursorIndex = start;
                }
            } else {
                if (CursorIndex > 0) {
                    int a = charOffsets[CursorIndex - 1];
                    int b = charOffsets[CursorIndex];
                    editText(a, b - a, "");
                    CursorIndex--;
                }
            }

            CursorVisible = true;
            CursorTime = 0.0f;
        }

        if (IsKeyPressed(KEY_DELETE)) {
            if (CursorIndex < (int)charOffsets.size() - 1) {
                int a = charOffsets[CursorIndex];
                int b = charOffsets[CursorIndex + 1];
                editText(a, b - a, "");
            }

            CursorVisible = true;
            CursorTime = 0.0f;
        }

        if (IsKeyPressed(KEY_LEFT) or IsKeyRepeated(KEY_LEFT)) {
            if (IsKeyDown(KEY_LEFT_CONTROL)) {
                while (CursorIndex > 0) {
                    unsigned char c = Text[charOffsets[CursorIndex - 1]];

                    if (c == ' ' or c == '.' or c == ',' or
                        c == ':' or c == ';' or c == '?' or
                        c == '!' or c == '/' or c == '\\' or
                        c == '\'' or c == '\"' or c == '\n')
                    {
                        break;
                    }

                    CursorIndex--;
                }

                CursorIndex--;
            } else {
                CursorIndex--;
            }

            if (CursorIndex < 0)
                CursorIndex = 0;

            CursorVisible = true;
            CursorTime = 0.0f;
        }

        if (IsKeyPressed(KEY_RIGHT) or IsKeyRepeated(KEY_RIGHT)) {
            int maxIndex = (int)charOffsets.size() - 1;

            if (IsKeyDown(KEY_LEFT_CONTROL)) {
                CursorIndex++;

                while (CursorIndex < maxIndex) {
                    unsigned char c = Text[charOffsets[CursorIndex]];

                    if (c == ' ' or c == '.' or c == ',' or
                        c == ':' or c == ';' or c == '?' or
                        c == '!' or c == '/' or c == '\\' or
                        c == '\'' or c == '\"' or c == '\n')
                    {
                        break;
                    }

                    CursorIndex++;
                }
            } else {
                CursorIndex++;
            }

            if (CursorIndex > maxIndex)
                CursorIndex = maxIndex;

            CursorVisible = true;
            CursorTime = 0.0f;
        }

        if (IsKeyDown(KEY_LEFT_CONTROL) and (IsKeyPressed(KEY_V) or IsKeyRepeated(KEY_V)) and ClipboardPasteAllowed) {
            std::string clipboardText = normalizeLine(SIMPLEUI_CORE::GetClipboardText());

            if (!clipboardText.empty()) {
                std::vector<int> offsets = getCharOffsets(clipboardText);
                int symbolsLeft = (MaxSymbols < 0 ? MaxSymbolsCap : MaxSymbols) - static_cast<int>(charOffsets.size()) + 1;

                if (symbolsLeft > 0 or MaxSymbols < 0) {
                    int b = (symbolsLeft >= (int)offsets.size()) ? (int)clipboardText.size() : offsets[symbolsLeft];
                    std::string toPaste = clipboardText.substr(0, b);
                    
                    bool allowed = true;
                    if (ClipboardPasteCondition and !ClipboardPasteCondition(toPaste)) allowed = false;

                    if (allowed) {
                        int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
                        editText(bytePos, 0, toPaste);
                        CursorIndex = cursorFromByte(bytePos + (int)toPaste.size());
                        CursorVisible = true; CursorTime = 0.0f;
                    }
                }
            }
        }

        if (EnterInputCondition != TextBoxNextLine::TEXTBOX_NEXTLINE_NOT_ALLOWED and (MaxSymbols > charOffsets.size() - 1 or MaxSymbols < 0)) {
            bool enter = IsKeyPressed(KEY_ENTER) or IsKeyRepeated(KEY_ENTER);

            if (enter) {
                bool ctrl = IsKeyDown(KEY_LEFT_CONTROL);
                bool shift = IsKeyDown(KEY_LEFT_SHIFT);

                bool allowed = false;

                if (EnterInputCondition == TextBoxNextLine::TEXTBOX_NEXTLINE_ENTER) allowed = true;
                if (EnterInputCondition == TextBoxNextLine::TEXTBOX_NEXTLINE_CTRL_ENTER and ctrl) allowed = true;
                if (EnterInputCondition == TextBoxNextLine::TEXTBOX_NEXTLINE_SHIFT_ENTER and shift) allowed = true;

                if (allowed) {
                    int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
                    editText(bytePos, 0, "\n");
                    CursorIndex = cursorFromByte(bytePos + 1);
                    CursorVisible = true; CursorTime = 0.0f;
                }
            }
        }

        if (IsKeyPressed(KEY_UP) or IsKeyRepeated(KEY_UP)) {
            int s = -1;
            int s1 = -1;
            int charI = -1;
            int charI1 = -1;
            for (int i = CursorIndex - 1; i >= 0; i--) {
                if (Text[charOffsets[i]] == '\n') {
                    if (s == -1) {
                        s = charOffsets[i + 1];
                        charI = i + 1;
                    } else {
                        s1 = charOffsets[i + 1];
                        charI1 = i + 1;
                        break;
                    }
                }

                if (i == 0) {
                    if (s == -1) s = 0;
                    if (s1 == -1) s1 = 0;
                }
            }

            if (s == -1 or s1 == -1) return;

            std::string textBeforeCursorOnLine = (s == -1 ? "" : Text.substr(s, charOffsets[CursorIndex] - s));
            std::string textBeforeCursorOnPreviousLine = (s1 == -1 ? "" : Text.substr(s1, ((s - s1 > 0) ? (s - s1 - 1) : 0)));

            float currentX = MeasureTextEx(getFont(FontFaceIndex), textBeforeCursorOnLine.c_str(), textParams.z, Spacing).x;

            int left = charI1;
            int right = (charI > 0) ? charI - 1 : charI1;
            int targetCharI = left;

            while (left <= right) {
                int mid = left + (right - left) / 2;
                std::string prefix = Text.substr(s1, charOffsets[mid] - s1);
                float midX = MeasureTextEx(getFont(FontFaceIndex), prefix.c_str(), textParams.z, Spacing).x;

                if (midX <= currentX) {
                    targetCharI = mid;
                    left = mid + 1;
                } else {
                    right = mid - 1;
                }
            }

            if (targetCharI < ((charI > 0) ? charI - 1 : charI1)) {
                std::string prefix1 = Text.substr(s1, charOffsets[targetCharI] - s1);
                float x1 = MeasureTextEx(getFont(FontFaceIndex), prefix1.c_str(), textParams.z, Spacing).x;

                std::string prefix2 = Text.substr(s1, charOffsets[targetCharI + 1] - s1);
                float x2 = MeasureTextEx(getFont(FontFaceIndex), prefix2.c_str(), textParams.z, Spacing).x;

                if ((x2 - currentX) < (currentX - x1)) {
                    targetCharI++;
                }
            }
            if (targetCharI == -1) return;
            CursorIndex = targetCharI;
            CursorVisible = true;
            CursorTime = 0.0f;
        }

        if (IsKeyPressed(KEY_DOWN) or IsKeyRepeated(KEY_DOWN)) {
            int s = -1;
            int s1 = -1;
            int s2 = -1;
            int charI = -1;
            int charI1 = -1;
            int charI2 = -1;

            for (int i = CursorIndex - 1; i >= 0; i--) {
                if (Text[charOffsets[i]] == '\n') {
                    s = charOffsets[i + 1];
                    charI = i + 1;
                    break;
                }
            }

            if (s == -1) {
                s = 0;
                charI = 0;
            }

            for (size_t i = CursorIndex; i < charOffsets.size(); i++) {
                if (charOffsets[i] >= Text.size()) {
                    if (s1 != -1 and s2 == -1) {
                        s2 = Text.size();
                        charI2 = i;
                    }
                    break;
                }

                if (Text[charOffsets[i]] == '\n') {
                    if (s1 == -1) {
                        s1 = charOffsets[i + 1];
                        charI1 = i + 1;
                    } else {
                        s2 = charOffsets[i];
                        charI2 = i;
                        break;
                    }
                }
            }

            if (s1 == -1) return;

            if (s2 == -1) {
                s2 = Text.size();
                charI2 = charOffsets.size() - 1;
            }

            std::string textBeforeCursorOnLine = Text.substr(s, charOffsets[CursorIndex] - s);
            float currentX = MeasureTextEx(getFont(FontFaceIndex), textBeforeCursorOnLine.c_str(), textParams.z, Spacing).x;

            int left = charI1;
            int right = charI2;
            int targetCharI = left;

            while (left <= right) {
                int mid = left + (right - left) / 2;
                std::string prefix = Text.substr(s1, charOffsets[mid] - s1);
                float midX = MeasureTextEx(getFont(FontFaceIndex), prefix.c_str(), textParams.z, Spacing).x;

                if (midX <= currentX) {
                    targetCharI = mid;
                    left = mid + 1;
                } else {
                    right = mid - 1;
                }
            }

            if (targetCharI < charI2) {
                std::string prefix1 = Text.substr(s1, charOffsets[targetCharI] - s1);
                float x1 = MeasureTextEx(getFont(FontFaceIndex), prefix1.c_str(), textParams.z, Spacing).x;

                std::string prefix2 = Text.substr(s1, charOffsets[targetCharI + 1] - s1);
                float x2 = MeasureTextEx(getFont(FontFaceIndex), prefix2.c_str(), textParams.z, Spacing).x;

                if ((x2 - currentX) < (currentX - x1)) {
                    targetCharI++;
                }
            }

            CursorIndex = targetCharI;
            CursorVisible = true;
            CursorTime = 0.0f;
        }
    }
}

void TextBox::Update(bool posOrSizeChanged) {
    if (lastUpdateFrame == GetCurrentContext()->framesSinceStart) return;
    lastUpdateFrame = GetCurrentContext()->framesSinceStart;

    if (GetCurrentContext()->FocusedTextBox != this) { CursorIndex = -1; CursorVisible = false; deleteText = true; }
    
    if (lastVisible != Visible) {
        GetCurrentContext()->sceneDirty = true;
        lastVisible = Visible;
    }

    if (!Visible) { CursorIndex = -1; CursorVisible = false; deleteText = true; if (posOrSizeChanged or posOrSizeChangedResult or Rotation != lastRotation) updateWhenWillBeVisible = true; return; }

    if (MaxSymbols > MaxSymbolsCap) MaxSymbols = MaxSymbolsCap;

    InputHandler();

    EventHandler();
    if (GetCurrentContext()->deletedObjectsByID[UniqueID]) return;

    if (posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation) {
        lastRotation = Rotation;
        UpdateRealObject2Dsize();
        UpdateRealObject2Dposition();
        lastFrameUpdatedRealProps = GetCurrentContext()->framesSinceStart;
    }

    SameUpdate();

    if (updateChildrenZIndex) {
        UpdateChildren(this);
    }

    Draw();

    bool tempRes = posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation;
    lastRotation = Rotation;
    posOrSizeChangedResult = false;
    updateWhenWillBeVisible = false;

    bool c = ClipDescendants;

    if (c) {
        SIMPLEUI_CONTEXT::ClipData clip = {
            RealPos.x, RealPos.y, RealSize.x, RealSize.y, 
            Roundness, RealRotation, 
            {Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
        };
        
        GetCurrentContext()->PushClip(clip);
    }

    for (int i = 0; i < Children.size(); i++) {
        Instance* child = Children[i];
        child->Update(tempRes);
    }

    if (c) GetCurrentContext()->PopClip();
};

size_t TextBox::size() {
    return charOffsets.size();
}

TextBox* TextBox::Clone() const {
    TextBox* i = new TextBox(*this);
    i->UpdateAllVectorPointers();
    i->posOrSizeChangedResult = true;

    i->BasicCloneOperation(const_cast<TextBox*>(this));

    i->cachedText.id = 0;
    i->cachedText.currentAtlas = nullptr;

    return i;
}

TextBox* TextBox::New(Instance* parent) {
    TextBox* i = new TextBox(parent);
    return i;
}


//!////////////////////////////////////////////////////////////
//!                      IMAGELABEL PART                     //
//!////////////////////////////////////////////////////////////


void ImageLabel::createLoader() {
    if (loader) delete loader;
    loader = new ImageLabelLoadWorker();
}

void ImageLabel::takePending() {
    if (!loader) createLoader();
    if (cleared) return;
    SIMPLEUI_CORE::Image img{};
    {
        std::lock_guard<std::mutex> lk(loader->pendingMutex);
        img = loader->pending;
        loader->pending = SIMPLEUI_CORE::Image{};
    }
    if (!img.data) return;

    if (imageIfMemory.data) SIMPLEUI_CORE::UnloadImage(imageIfMemory);
    imageIfMemory = img;
    currentPair = "";

    if (!UseAtlas and notAtlasTexture.id
        and notAtlasTexture.width == img.width
        and notAtlasTexture.height == img.height) {
        SIMPLEUI_CORE::UpdateTexture(notAtlasTexture, img.data);
    } else {
        updImg();
    }
}

void ImageLabel::updImg() {
    if (UseAtlas and lastA != UseAtlas) {
        if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
        notAtlasTexture.id = 0;
    } else if (!UseAtlas and lastA != UseAtlas) {
        if (tex.id and tex.currentAtlas) tex.currentAtlas->remove(tex);
    }

    if (UseAtlas) {
        if (tex.id == 0 and imageIfMemory.data and currentPair.empty()) {
            tex = LoadTextureOnAtlas(imageIfMemory, true);
            sizeOnAtlas = tex.size;
        } else if (tex.id != 0 and imageIfMemory.data and currentPair.empty()) {
            if ((sizeOnAtlas.x < imageIfMemory.width or sizeOnAtlas.y < imageIfMemory.height)) {
                UnloadTextureFromAtlas(tex);

                tex = LoadTextureOnAtlas(imageIfMemory, true);
                sizeOnAtlas = tex.size;
            } else {
                if (tex.currentAtlas) {
                    tex.currentAtlas->update(tex, imageIfMemory);
                    sizeOnAtlas = {(float)(imageIfMemory.width), (float)(imageIfMemory.height)};
                }
            }
        }
    } else {
        if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
        if (imageIfMemory.data) notAtlasTexture = SIMPLEUI_CORE::LoadTextureFromImage(imageIfMemory);
    }
}

ImageLabel::ImageLabel(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; };
ImageLabel::ImageLabel(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; }

ImageLabel::~ImageLabel() {
    if (loader) {
        if (loader->worker.joinable()) loader->worker.join();
        if (loader->pending.data) SIMPLEUI_CORE::UnloadImage(loader->pending);
        delete loader;
    }
    if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
    if (tex.id != 0 and imageIfMemory.data) UnloadTextureFromAtlas(tex);
    if (imageIfMemory.data) SIMPLEUI_CORE::UnloadImage(imageIfMemory);
}

void ImageLabel::SetImage(const std::string& name) {
    if (imageIfMemory.data) {
        SIMPLEUI_CORE::UnloadImage(imageIfMemory);
        imageIfMemory = SIMPLEUI_CORE::Image{};
        UnloadTextureFromAtlas(tex);
    }

    auto pair = GetImage(name);
    if (!pair.first.data) {
        if (imageNotFoundCooldown > 0.5f) {
            imageNotFoundCooldown = 0;
            SUI_LOG(SIMPLEUI_LOG::Warn, "Image \"" << name << "\" was not found (" << Name << " | " << this << ")");
        }

        imageNotFoundCooldown += GetCurrentContext()->DeltaTime;
    }

    tex = pair.second;
    sizeOnAtlas = tex.size;
    currentPair = name;

    if (loader) {
        std::lock_guard<std::mutex> lk(loader->pendingMutex);
        ++loader->generation;
        if (loader->pending.data) SIMPLEUI_CORE::UnloadImage(loader->pending);
        loader->pending = SIMPLEUI_CORE::Image{};
    }

    cleared = false;
}

void ImageLabel::GenMipmaps() {
    if (!UseAtlas and notAtlasTexture.id) {
        SIMPLEUI_CORE::GenTextureMipmaps(notAtlasTexture);
    }
}

void ImageLabel::ClearImage() {
    if (currentPair.empty() and imageIfMemory.data) {
        if (UseAtlas) {
            if (tex.id and tex.currentAtlas) tex.currentAtlas->remove(tex);
        } else {
            if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
            notAtlasTexture.id = 0;
        }

        if (imageIfMemory.data) UnloadImage(imageIfMemory);
        imageIfMemory.data = nullptr;
        imageIfMemory.width = 0;
        imageIfMemory.height = 0;

        cleared = true;
    }
}

void ImageLabel::Draw() {
    if (!Visible) return;

    Object2D::Draw();

    takePending();

    SIMPLEUI_CORE::Rectangle b = GetRotatedBounds();
    if (b.x + b.width + BorderThickness < 0
        or b.x - BorderThickness > GetCurrentContext()->winWidth
        or b.y + b.height + BorderThickness < 0
        or b.y - BorderThickness > GetCurrentContext()->winHeight) {
        return;
    }

    #ifdef SIMPLEUI_MOBILE
        if (GPUdeadTexturedObjects) {
            tex.id = 0;
            notAtlasTexture.id = 0;
            GPUdeadTexturedObjects = false;
        }
    #endif

    if (UseAtlas != lastA or !notAtlasTexture.id or !notAtlasTexture.id) {
        updImg();
        lastA = UseAtlas;
    }

    if ((UseAtlas ? tex.id : notAtlasTexture.id)) {
        SIMPLEUI_CORE::Vector2 s = {sizeOnAtlas.x, sizeOnAtlas.y};
        if (!UseAtlas) {
            s = {(float)notAtlasTexture.width, (float)notAtlasTexture.height};
        }

        SIMPLEUI_CORE::Rectangle destRec = { RealPos.x, RealPos.y, RealSize.x, RealSize.y };
        SIMPLEUI_CORE::Rectangle srcRec = { 0, 0, s.x, s.y };

        if (Overlay == ImageOverlayFormat::IMAGE_FIT) {
            float imageAspect = (float)s.x / s.y;
            float rectAspect = RealSize.x / RealSize.y;

            if (imageAspect > rectAspect) {
                float scaledHeight = RealSize.x / imageAspect;
                destRec.y += (RealSize.y - scaledHeight) / 2.0f;
                destRec.height = scaledHeight;
            } else {
                float scaledWidth = RealSize.y * imageAspect;
                destRec.x += (RealSize.x - scaledWidth) / 2.0f;
                destRec.width = scaledWidth;
            }
        } else if (Overlay == ImageOverlayFormat::IMAGE_CROP) {
            float imageAspect = (float)s.x / s.y;
            float rectAspect = RealSize.x / RealSize.y;

            if (imageAspect > rectAspect) {
                float cropWidth = s.y * rectAspect;
                srcRec.x = (s.x - cropWidth) / 2.0f;
                srcRec.width = cropWidth;
            } else {
                float cropHeight = s.x / rectAspect;
                srcRec.y = (s.y - cropHeight) / 2.0f;
                srcRec.height = cropHeight;
            }
        }

        srcRec.x = std::floorf(srcRec.x);
        srcRec.y = std::floorf(srcRec.y);
        srcRec.width = std::ceilf(srcRec.width);
        srcRec.height = std::ceilf(srcRec.height);

        destRec.x = std::floorf(destRec.x);
        destRec.y = std::floorf(destRec.y);
        destRec.width = std::ceilf(destRec.width);
        destRec.height = std::ceilf(destRec.height);

        if (UseAtlas) {
            SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, RealPos, RealSize, srcRec, destRec, { OriginOffset.x + Origin.x * RealSize.x, OriginOffset.y + Origin.y * RealSize.y }, RealRotation, { ImageColor.r, ImageColor.g, ImageColor.b, (unsigned char)(ImageColor.a * (1 - ImageTransparency)) }, (RoundImage ? Roundness : 0), ImageGradientIndex, ImageGradientRotation);
        } else {
            SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(notAtlasTexture, RealPos, RealSize, srcRec, destRec, { OriginOffset.x + Origin.x * RealSize.x, OriginOffset.y + Origin.y * RealSize.y }, RealRotation, { ImageColor.r, ImageColor.g, ImageColor.b, (unsigned char)(ImageColor.a * (1 - ImageTransparency)) }, (RoundImage ? Roundness : 0), ImageGradientIndex, ImageGradientRotation);
        }
    } else {
        if (currentPair.empty() or imageIfMemory.data) return;
        SetImage(currentPair);
    }
}

void ImageLabel::UpdateImageFromMemory(const std::string& type, std::vector<unsigned char> data) {
    if (!loader) createLoader();

    if (loader->decoding.exchange(true)) return;
    if (loader->worker.joinable()) loader->worker.join();

    loader->worker = std::thread([this, type, data = std::move(data), g = ++loader->generation] {
        SIMPLEUI_CORE::Image img = SIMPLEUI_CORE::LoadImageFromMemory(type.c_str(), data.data(), (int)data.size());

        if (img.data) {
            std::lock_guard<std::mutex> lk(loader->pendingMutex);
            if (loader->generation != g) {
                SIMPLEUI_CORE::UnloadImage(img);
            } else {
                if (loader->pending.data) SIMPLEUI_CORE::UnloadImage(loader->pending);
                loader->pending = img;
            }
        }

        loader->decoding = false;
    });

    cleared = false;
}

ImageLabel* ImageLabel::Clone() const {
    ImageLabel* i = new ImageLabel(*this);
    i->UpdateAllVectorPointers();
    i->posOrSizeChangedResult = true;
    i->loader = nullptr;
    i->notAtlasTexture = SIMPLEUI_CORE::Texture{};
    i->cleared = false;

    i->BasicCloneOperation(const_cast<ImageLabel*>(this));

    if (imageIfMemory.data) {
        i->imageIfMemory = SIMPLEUI_CORE::ImageCopy(imageIfMemory);
        i->tex.id = 0;
        i->updImg();
    }

    return i;
}

ImageLabel* ImageLabel::New(Instance* parent) {
    ImageLabel* i = new ImageLabel(parent);
    return i;
}


//!////////////////////////////////////////////////////////////
//!                   TEXTURELABEL PART                      //
//!////////////////////////////////////////////////////////////


void TextureLabel::SetSize(int w, int h) {
    if (texture.id == 0 or texture.width != w or texture.height != h or !owner) {
        owner = true;
        if (texture.id != 0) SIMPLEUI_CORE::UnloadTexture(texture);

        SIMPLEUI_CORE::Image img = SIMPLEUI_CORE::GenImageColor(w, h, SIMPLEUI_CORE::BLANK);
        texture = SIMPLEUI_CORE::LoadTextureFromImage(img);
        SIMPLEUI_CORE::UnloadImage(img);
    }
}

TextureLabel::TextureLabel(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; };
TextureLabel::TextureLabel(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; }

TextureLabel::~TextureLabel() {
    if (texture.id != 0 and owner) SIMPLEUI_CORE::UnloadTexture(texture);
}

void TextureLabel::Draw() {
    if (Visible) {
        Object2D::Draw();

        #ifdef SIMPLEUI_MOBILE
            if (GPUdeadTexturedObjects) {
                texture.id = 0;

                if (img.data) {
                    UpdateData(img.data, img.width, img.height);
                }

                GPUdeadTexturedObjects = false;
            }
        #endif

        if (imageLoadedWhileNotReady) {
            imageLoadedWhileNotReady = false;

            if (img.data != nullptr) {
                if (texture.id != 0 and owner) SIMPLEUI_CORE::UnloadTexture(texture);

                owner = true;
                texture = SIMPLEUI_CORE::LoadTextureFromImage(img);
                SIMPLEUI_CORE::SetTextureFilter(texture, SIMPLEUI_CORE::FILTER_BILINEAR);
                SIMPLEUI_CORE::UnloadImage(img);
            }
        }

        SIMPLEUI_CORE::Rectangle b = GetRotatedBounds();
        if (b.x + b.width + BorderThickness < 0
            or b.x - BorderThickness > GetCurrentContext()->winWidth
            or b.y + b.height + BorderThickness < 0
            or b.y - BorderThickness > GetCurrentContext()->winHeight) {
            return;
        }

        if (texture.id == 0) {
            return;
        }

        SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(texture, RealPos, RealSize, { 0,0,(float)texture.width,(float)texture.height }, { RealPos.x, RealPos.y, RealSize.x, RealSize.y }, { Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y }, RealRotation, TextureColor, {RoundTexture ? Roundness : 0});
    }
}

void TextureLabel::UpdateWithType(const std::string& type, std::vector<unsigned char>& data) {
    if (!SIMPLEUI_CORE::IsWindowReady()) {
        if (imageLoadedWhileNotReady) {
            SIMPLEUI_CORE::UnloadImage(img);
        }
    }

    img = SIMPLEUI_CORE::LoadImageFromMemory(type.c_str(), data.data(), data.size());

    if (img.data == nullptr) return;
    if (texture.id != 0 and owner) SIMPLEUI_CORE::UnloadTexture(texture);

    if (SIMPLEUI_CORE::IsWindowReady()) {
        imageLoadedWhileNotReady = false;

        owner = true;
        texture = SIMPLEUI_CORE::LoadTextureFromImage(img);
        SIMPLEUI_CORE::GenTextureMipmaps(texture);
        SIMPLEUI_CORE::SetTextureFilter(texture, SIMPLEUI_CORE::FILTER_BILINEAR);
        SIMPLEUI_CORE::UnloadImage(img);
    } else {
        imageLoadedWhileNotReady = true;
    }
}

void TextureLabel::UpdateData(std::vector<char>& data, int w, int h) {
    SetSize(w, h);
    SIMPLEUI_CORE::UpdateTexture(texture, data.data());
    owner = true;
}

void TextureLabel::UpdateData(const void* rgba, int w, int h) {
    SetSize(w, h);
    SIMPLEUI_CORE::UpdateTexture(texture, rgba);
    owner = true;
}

TextureLabel* TextureLabel::Clone() const {
    TextureLabel* i = new TextureLabel(*this);
    i->UpdateAllVectorPointers();
    i->posOrSizeChangedResult = true;

    i->BasicCloneOperation(const_cast<TextureLabel*>(this));

    i->owner = false;
    i->texture = SIMPLEUI_CORE::Texture{};

    return i;
}

TextureLabel* TextureLabel::New(Instance* parent) {
    TextureLabel* i = new TextureLabel(parent);
    return i;
}


//!////////////////////////////////////////////////////////////
//!              MANAGEMENT FUNCTIONS PART                   //
//!////////////////////////////////////////////////////////////

SIMPLEUI_CORE::Vector2 GetTextOffset(TextAnchorEnum anchor) {
	float offsetX{};
	float offsetY{};

	switch (anchor) {
	case TextAnchorEnum::N: { offsetX = 0.5; offsetY = 0; break; }
	case TextAnchorEnum::NE: { offsetX = 1; offsetY = 0; break; }
	case TextAnchorEnum::E: { offsetX = 1; offsetY = 0.5; break; }
	case TextAnchorEnum::SE: { offsetX = 1; offsetY = 1; break; }
	case TextAnchorEnum::S: { offsetX = 0.5; offsetY = 1; break; }
	case TextAnchorEnum::SW: { offsetX = 0; offsetY = 1; break; }
	case TextAnchorEnum::W: { offsetX = 0; offsetY = 0.5; break; }
	case TextAnchorEnum::NW: { offsetX = 0; offsetY = 0; break; }
	default: { offsetX = 0.5; offsetY = 0.5; };
	}

	return { offsetX, offsetY };
}

SIMPLEUI_CORE::Vector3 GetTextCFrame(const char* text, FT_TextManagement::FT_Font& font, 
	SIMPLEUI_CORE::Rectangle rec, TextAnchorEnum anchor, int maxTextSize, int Spacing) {
	if (maxTextSize < 0 or maxTextSize > rec.height) maxTextSize = rec.height;

	int endX{};
	int endY{};
	float endSize = 1;
	float sizeMax = maxTextSize;
	SpecialVector2 textSize{};

	while (endSize < sizeMax) {
		float middle = (endSize + sizeMax + 1) / 2;
		textSize = MeasureTextEx(font, text, middle, Spacing);
		if (textSize.x <= rec.width and textSize.y <= rec.height) endSize = middle;
		else sizeMax = middle - 1;
	}

	if (endSize > maxTextSize) endSize = maxTextSize;
	SIMPLEUI_CORE::Vector2 ofst = GetTextOffset(anchor);
	float offsetX = ofst.x;
	float offsetY = ofst.y;

	endX = offsetX * (rec.width - textSize.x); if (endX < 0) endX = 0;
	endY = offsetY * (rec.height - textSize.y);  if (endY < 0) endY = 0;

	return { (float)endX, (float)endY, (float)endSize };
}

void SIMPLEUI_CONTEXT::CollectDeadObjects() {
    for (int i = 0; i < WillDelete.size(); i++) {
        //GetCurrentContext()->freeIDs.push_back(WillDelete[i]->UniqueID);
        delete WillDelete[i];
    }

    WillDelete.clear();
}

void Delete(Instance* ptr) {
	if (!ptr) return;
	if (ptr == GetRoot()) {
		SUI_LOG(SIMPLEUI_LOG::Warn, "Root object has resistance from deleting");
		return;
	}
	if (ptr->DestroyCalled) return;
	ptr->DestroyCalled = true;

	GetCurrentContext()->deletedObjectsByID[ptr->UniqueID] = 1;

	GetCurrentContext()->sceneDirty = true;

	auto it = GetCurrentContext()->ActiveSafeAnimationsLinks.find(ptr);
	if (it != GetCurrentContext()->ActiveSafeAnimationsLinks.end()) {
		while (it->second.size()) {
			Animate::StopAnimation(it->second[0]);
		}

		GetCurrentContext()->ActiveSafeAnimationsLinks.erase(it);
	}

	auto it2 = GetCurrentContext()->SafeActiveSignals.find(ptr);
	if (it2 != GetCurrentContext()->SafeActiveSignals.end()) {
		for (auto sig : it2->second) {
			delete sig;
		}

		GetCurrentContext()->SafeActiveSignals.erase(it2);
	}

	ptr->SetParent(nullptr);
	ptr->DeleteAllChildren();

	if (ptr == GetCurrentContext()->FocusedTextBox) GetCurrentContext()->FocusedTextBox = nullptr;
	if (ptr == GetCurrentContext()->HigherObject) GetCurrentContext()->HigherObject = nullptr;

	GetCurrentContext()->WillDelete.push_back(ptr);
}

void DrawFrame(Instance* StartInstance) {
    GetCurrentContext()->sceneDirty = false;

    std::function<void(Instance*)> GPUdeadRec = [&GPUdeadRec](Instance* parent){
        if (Is2DInheritor(parent)) {
            static_cast<Object2D*>(parent)->GPUdeadTexturedObjects = true;
        }
        for (Instance* child : parent->Children) {
            GPUdeadRec(child);
        }
    };

    #ifdef SIMPLEUI_MOBILE
        if (SIMPLEUI_CORE::GetCurrentCoreContext()->inBackground) {
            if (SIMPLEUI_CORE::GetCurrentCoreContext()->ownsWindow) SIMPLEUI_CORE::EndDrawing();
            return;
        }

        if (SIMPLEUI_CORE::GetCurrentCoreContext()->needsGpuReload and SDL_GL_GetCurrentContext()) {
            SIMPLEUI_CORE::GetCurrentCoreContext()->needsGpuReload = false;
			
            GetCurrentContext()->rectangleRoundnessShader = LoadNewShaderFromMemory(SIMPLEUI_SHADER::GetVert(), SIMPLEUI_SHADER::GetFrag());
            GetCurrentContext()->currentCustomShader = -1;

            while (!GetCurrentContext()->AtlasArray.empty()) {
                delete GetCurrentContext()->AtlasArray[0];
            }

            GetCurrentContext()->AtlasesToDelete.clear();

           	RectGPU::Invalidate();
			GetCurrentContext()->updateStaticShader = true;

            GetCurrentContext()->atlasScratch.id = 0;
            GetCurrentContext()->atlasScratch.texture.id = 0;
            GetCurrentContext()->atlasScratch.texture.width = 0;
            GetCurrentContext()->atlasScratch.texture.height = 0;

            for (auto& [id, grad] : GetCurrentContext()->gradients) {
                grad->tex.id = 0;
                grad->tex.size.x = 0;
                grad->tex.size.y = 0;
                grad->needUpdate = true;
            }

            for (FT_TextManagement::FT_Font& font : GetCurrentContext()->Fonts) {
                font.glyphs_.clear();
                font.lineCache.clear();
                font.bigLayouts.clear();
                font.layouts.clear();
            }

			GetCurrentContext()->GlyphAtlas = nullptr;

            for (auto& [str, pair] : GetCurrentContext()->loadedImages) {
                pair.second = LoadTextureOnAtlas(pair.first, true);
            }

            GPUdeadRec(StartInstance);
        }
    #endif

    if (SIMPLEUI_CORE::GetCurrentCoreContext()->ownsWindow) {
        SIMPLEUI_CORE::BeginDrawing();

        #ifdef SIMPLEUI_MOBILE
            if (SIMPLEUI_CORE::GetCurrentCoreContext()->needsGpuReload) {
                SIMPLEUI_CORE::EndDrawing();
                return;
            }
        #endif

        SIMPLEUI_CORE::ClearBackground(GetCurrentContext()->windowColor);
    }

    StartInstance->Update(GetCurrentContext()->windowSizeChanged);
    FlushRectanglesBatch();

    if (SIMPLEUI_CORE::GetCurrentCoreContext()->ownsWindow) {
        SIMPLEUI_CORE::EndDrawing();
    }
}

void UpdateHigher(Instance* StartInstance) {
	Object2D* best = nullptr;
	int maxDepth = -1;

	std::function<bool(Instance*, int)> getTop = [&getTop, &best, &maxDepth](Instance* parent, int localDepth) -> bool {
		bool foundInThisBranch = false;

		if (parent->Class == SCROLLFRAME and static_cast<ScrollFrame*>(parent)->ClipDescendants) {
			ScrollFrame* scroll = static_cast<ScrollFrame*>(parent);

			for (auto sector : scroll->sectorsOnView) {
				SIMPLEUI_CORE::Vector2 mousePosOnScroll = { 
					GetCurrentContext()->mousePosition.x - scroll->RealPos.x + scroll->CanvasPosition.x * scroll->RealSize.x + scroll->CanvasPositionOffset.x, 
					GetCurrentContext()->mousePosition.y - scroll->RealPos.y + scroll->CanvasPosition.y * scroll->RealSize.y + scroll->CanvasPositionOffset.y 
				};
				if (!(sector->X * SCROLLFRAME_GRID_SIZE <= mousePosOnScroll.x and (sector->X + 1) * SCROLLFRAME_GRID_SIZE > mousePosOnScroll.x and
					sector->Y * SCROLLFRAME_GRID_SIZE <= mousePosOnScroll.y and (sector->Y + 1) * SCROLLFRAME_GRID_SIZE > mousePosOnScroll.y)) {
					continue;
				}

				for (auto& [id, child] : sector->Objects) {
					if (child == parent) continue;
					int nextDepth = localDepth;
					bool isTarget = false;

					if (GetCurrentContext()->deletedObjectsByID[id]) continue;

					if (!Is2DInheritor(child)) {
						if (getTop(child, nextDepth)) {
							foundInThisBranch = true;
						}

						if (foundInThisBranch) {
							return true;
						}
					} else {
						auto obj = static_cast<Object2D*>(child);

						if (!obj->Visible) continue;
						nextDepth = localDepth + 1;
						if (obj->Active and obj->PointInObject(GetCurrentContext()->mousePosition)) {
							isTarget = true;
						}

						if (getTop(child, nextDepth)) {
							foundInThisBranch = true;
						}

						if (isTarget) {
							if (nextDepth > maxDepth or (nextDepth == maxDepth and (!best or obj->ZIndex > best->ZIndex))) {
								best = obj;
								maxDepth = nextDepth;
								foundInThisBranch = true;
							}
						}

						if (foundInThisBranch) {
							return true;
						}
					}
				}
			}
		} else {
			if (Is2DInheritor(parent)) {
				Object2D* o = static_cast<Object2D*>(parent);
				if (o->ClipDescendants and !o->PointInObject(GetCurrentContext()->mousePosition)) return false;
			}

			for (auto it = parent->Children.rbegin(); it != parent->Children.rend(); it++) {
				Instance* child = *it;

				int nextDepth = localDepth;
				bool isTarget = false;

				if (!Is2DInheritor(child)) {
					if (getTop(child, nextDepth)) {
						foundInThisBranch = true;
					}

					if (foundInThisBranch) {
						return true;
					}
				} else {
					auto obj = static_cast<Object2D*>(child);

					if (!obj->Visible) continue;
					nextDepth = localDepth + 1;
					if (obj->Active and obj->PointInObject(GetCurrentContext()->mousePosition)) {
						isTarget = true;
					}

					if (getTop(child, nextDepth)) {
						foundInThisBranch = true;
					}

					if (isTarget) {
						if (nextDepth > maxDepth or (nextDepth == maxDepth and (!best or obj->ZIndex > best->ZIndex))) {
							best = obj;
							maxDepth = nextDepth;
							foundInThisBranch = true;
						}
					}

					if (foundInThisBranch) {
						return true;
					}
				}
			}
		}

		return foundInThisBranch;
	};

	getTop(StartInstance, 0);
	GetCurrentContext()->PreviousHigherObject = GetCurrentContext()->HigherObject;
	GetCurrentContext()->HigherObject = best;
}


//!////////////////////////////////////////////////////////////
//!                     DEBUG PART                           //
//!////////////////////////////////////////////////////////////


void SIMPLEUI_DEBUG::ToggleFPS() {
    auto upd = []() {
        if (!GetCurrentContext()->labelFPS) return;

        GetCurrentContext()->labelFPS->Text = "  " + std::to_string(GetCurrentContext()->accurateFPS) + " FPS  ";
        SIMPLEUI_CORE::Color c =
            (GetCurrentContext()->accurateFPS > 200) ? SIMPLEUI_CORE::Color{ 153, 255, 204, 255 } :
            (GetCurrentContext()->accurateFPS > 120) ? SIMPLEUI_CORE::Color{ 0, 255, 0, 255 } :
            (GetCurrentContext()->accurateFPS > 60) ? SIMPLEUI_CORE::Color{ 255, 255, 102, 255 } :
            (GetCurrentContext()->accurateFPS > 30) ? SIMPLEUI_CORE::Color{ 255, 178, 102, 255 } :
            (GetCurrentContext()->accurateFPS > 15) ? SIMPLEUI_CORE::Color{ 255, 102, 102, 255 } :
            SIMPLEUI_CORE::Color{ 255, 0, 0, 255 };
        GetCurrentContext()->labelFPS->TextColor = c;
    };

    if (!GetCurrentContext()->background) {
        GetCurrentContext()->background = Object2D::New(GetRoot());
        GetCurrentContext()->background->BackgroundTransparency = 0.3;
        GetCurrentContext()->background->BackgroundColor = { 30, 30, 30, 255 };
        GetCurrentContext()->background->BorderColor = { 40, 40, 40, 255 };
        GetCurrentContext()->background->BorderTransparency = 0.5;
        GetCurrentContext()->background->BorderThickness = 2;
        GetCurrentContext()->background->Name = "Frametime debug";
        GetCurrentContext()->background->Active = false;

        float Y = 0.3;
#ifdef EXCLUDE_SIMPLEUI_EXTENSION
        Y = 0.05;
#endif

        GetCurrentContext()->background->Size = { 0.2, Y };
        GetCurrentContext()->background->Position = { 0.8, 0 };
        GetCurrentContext()->background->PositionOffset = { -3, 3 };
        GetCurrentContext()->background->ZIndex = 10000000;
        GetCurrentContext()->background->Visible = false;
        GetCurrentContext()->background->Roundness = 0.075;
    }

    if (!GetCurrentContext()->labelFPS and GetCurrentContext()->background) {
        GetCurrentContext()->labelFPS = TextLabel::New(GetCurrentContext()->background);
        GetCurrentContext()->labelFPS->BackgroundTransparency = 0.9;
        GetCurrentContext()->labelFPS->BackgroundColor = { 0, 0, 0, 255 };
        GetCurrentContext()->labelFPS->TextSize = -1;
        GetCurrentContext()->labelFPS->Name = "FPS label";
        GetCurrentContext()->labelFPS->Active = false;

        float Y = 0.15;
#ifdef EXCLUDE_SIMPLEUI_EXTENSION
        Y = 1;
#endif

        GetCurrentContext()->labelFPS->Size = { 1, Y };
        GetCurrentContext()->labelFPS->Roundness = 0.3;

        ChangedSignal<long>::New(GetCurrentContext()->accurateFPS, [upd]() {
            upd();
        });
    }

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
    if (!GetCurrentContext()->msGRAPH and GetCurrentContext()->background) {
        GetCurrentContext()->msGRAPH = GraphBuilder::New(GetCurrentContext()->background);
        GetCurrentContext()->msGRAPH->Size = { 0.9, 0.78 };
        GetCurrentContext()->msGRAPH->Position = { 0.05, 0.2 };
        GetCurrentContext()->msGRAPH->BackgroundTransparency = 0.9;
        GetCurrentContext()->msGRAPH->BackgroundColor = { 0, 0, 0, 255 };
        GetCurrentContext()->msGRAPH->Roundness = 0.1;
        GetCurrentContext()->msGRAPH->Name = "Frametime graph";
        GetCurrentContext()->msGRAPH->IndependentValuesX = true;
        GetCurrentContext()->msSEQ = GetCurrentContext()->msGRAPH->CreateSequence("s");
        GetCurrentContext()->msGRAPH->SetSequenceThickness(GetCurrentContext()->msSEQ, 2);
        GetCurrentContext()->msGRAPH->SetSequenceColor(GetCurrentContext()->msSEQ, SIMPLEUI_CORE::Color{190, 190, 190, 255});
        GetCurrentContext()->msGRAPH->MinimalValueToTextFunction([](long double value) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.2Lf", value * 1000);
            std::string s = buf;
            return s + " ms ";
        });
        GetCurrentContext()->msGRAPH->MaximalValueToTextFunction([](long double value) { 
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.2Lf", value * 1000);
            std::string s = buf;
            return s + " ms ";
        });
        GetCurrentContext()->msGRAPH->SizeOfLeftInfo = { 0, 0.3 };
        GetCurrentContext()->msGRAPH->TextColor = { 190, 190, 190, 255 };

        size_t seq = GetCurrentContext()->msGRAPH->CreateSequence("s");
        GetCurrentContext()->msGRAPH->SetSequenceThickness(seq, 2);
        GetCurrentContext()->msGRAPH->SetSequenceColor(seq, SIMPLEUI_CORE::Color{ 170, 0, 0, 255 });
        GetCurrentContext()->msGRAPH->AddValueToSequence(seq, 0.017);
        GetCurrentContext()->msGRAPH->AddValueToSequence(seq, 0.017);
    }
#endif

    upd();

    if (GetCurrentContext()->background) {
        GetCurrentContext()->background->Visible = !GetCurrentContext()->background->Visible;
        GetCurrentContext()->fpsVisible = GetCurrentContext()->background->Visible;
    }
}

void SIMPLEUI_DEBUG::updateGraph() {
#ifndef EXCLUDE_SIMPLEUI_EXTENSION
    if (!GetCurrentContext()->msGRAPH or !GetCurrentContext()->msGRAPH->Visible) {
        GetCurrentContext()->msBuffer.clear();
        GetCurrentContext()->msAccum = 0.0;
        return;
    }

    GetCurrentContext()->msBuffer.push_back(GetCurrentContext()->DeltaTime);
    GetCurrentContext()->msAccum += GetCurrentContext()->DeltaTime;

    if (GetCurrentContext()->msAccum < GetCurrentContext()->msFlushInterval) return;

    size_t current = GetCurrentContext()->msGRAPH->GetSequenceValues(GetCurrentContext()->msSEQ).size();
    size_t incoming = std::min(GetCurrentContext()->msBuffer.size(), GetCurrentContext()->msMaxPoints);
    size_t skip = GetCurrentContext()->msBuffer.size() - incoming;

    size_t overflow = (current + incoming > GetCurrentContext()->msMaxPoints) ? current + incoming - GetCurrentContext()->msMaxPoints : 0;
    for (size_t i = 0; i < overflow; i++) {
        GetCurrentContext()->msGRAPH->RemoveIndexFromSequence(GetCurrentContext()->msSEQ, 0);
    }

    for (size_t i = skip; i < GetCurrentContext()->msBuffer.size(); i++) {
        GetCurrentContext()->msGRAPH->AddValueToSequence(GetCurrentContext()->msSEQ, GetCurrentContext()->msBuffer[i]);
    }

    GetCurrentContext()->msBuffer.clear();
    GetCurrentContext()->msAccum = 0.0;
#endif
}

void SIMPLEUI_DEBUG::ToggleFrameTimeGraph() {
    if (!GetCurrentContext()->ALLOW_DEBUG) return;
#ifndef EXCLUDE_SIMPLEUI_EXTENSION
    ToggleFPS();
    if (GetCurrentContext()->msGRAPH) {
        GetCurrentContext()->msGRAPH->Visible = !GetCurrentContext()->msGRAPH->Visible;

        if (GetCurrentContext()->labelFPS) {
            GetCurrentContext()->labelFPS->Size.y = GetCurrentContext()->msGRAPH->Visible ? 0.15 : 1;
        }

        if (GetCurrentContext()->background) {
            GetCurrentContext()->background->Size.y = GetCurrentContext()->msGRAPH->Visible ? 0.3 : 0.05;
        }
    }
    ToggleFPS();
#endif
}

void SIMPLEUI_DEBUG::Print(const std::string& text) {
    if (!GetCurrentContext()->console) { GetCurrentContext()->textQueue.push_back(text); return; }
    TextLabel* sas = TextLabel::New(GetCurrentContext()->console);
    sas->BackgroundTransparency = 1;
    sas->TextColor = typeColor[GetCurrentContext()->currentColor]; sas->TextSize = -1;
    sas->FontFace = GetCurrentContext()->BASIC_FONT_NAME;
    sas->TextAnchor = TextAnchorEnum::W;
    int n = GetCurrentContext()->console->Children.size();
    sas->Name = std::to_string(n);
    sas->Text = text;
    sas->Size = SIMPLEUI_CORE::Vector2{ 1, 0.05 };
    sas->Position = SIMPLEUI_CORE::Vector2{ 0, 0.05f * (n - 1) };
    GetCurrentContext()->console->CanvasSize.y += 0.05 - (n > 20 ? 0 : 0.05);
    GetCurrentContext()->console->CanvasPosition.y = GetCurrentContext()->console->CanvasSize.y - 1;
}

int SIMPLEUI_DEBUG::getCurrentMaxFPS() {
    return typeFPS[GetCurrentContext()->currentFPSindex] == 0 ? SIMPLEUI_CORE::GetMonitorRefreshRate(SIMPLEUI_CORE::GetCurrentMonitor()) : typeFPS[GetCurrentContext()->currentFPSindex];
}

void SIMPLEUI_DEBUG::initDebug() {
    if (GetCurrentContext()->debugMenu) return;
    GetCurrentContext()->debugMenu = Object2D::New(GetRoot());
    GetCurrentContext()->debugMenu->Size = SIMPLEUI_CORE::Vector2{ 1,1 };
    GetCurrentContext()->debugMenu->BackgroundTransparency = 0.9;
    GetCurrentContext()->debugMenu->BackgroundColor = DefaultDebugColor;
    GetCurrentContext()->debugMenu->Visible = false;
    GetCurrentContext()->debugMenu->ZIndex = 100000;
    GetCurrentContext()->debugMenu->Name = "debugMenu";

    TextLabel* lowerName = TextLabel::New(GetCurrentContext()->debugMenu);
    lowerName->Name = "debugName";
    lowerName->Text = "(F2) Debug Menu";
    lowerName->BackgroundColor = { 0,0,0,255 };
    lowerName->TextSize = -1;
    lowerName->TextColor = DefaultDebugColor;
    lowerName->Position = SIMPLEUI_CORE::Vector2{ 0.03f, 0.9f };
    lowerName->Size = SIMPLEUI_CORE::Vector2{ 0.24, 0.1 };
    lowerName->TextAnchor = TextAnchorEnum::SE;
    lowerName->BackgroundTransparency = 1;
    lowerName->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;

    /************************
    *       Settings        *
    ************************/

    Object2D* SettingsFrame = Object2D::New(GetCurrentContext()->debugMenu);
    SettingsFrame->Size = SIMPLEUI_CORE::Vector2{ 0.4, 0.25 };
    SettingsFrame->Position = SIMPLEUI_CORE::Vector2{ 0.04, 0.03 };
    SettingsFrame->BackgroundTransparency = 0.2;
    SettingsFrame->BorderColor = DefaultDebugColor;
    SettingsFrame->BackgroundColor = { 0,0,0,255 };
    SettingsFrame->BorderThickness = 3;
    SettingsFrame->Name = "SettingsFrame";

    TextLabel* SettingsName = TextLabel::New(SettingsFrame);
    SettingsName->Name = "SettingsName";
    SettingsName->Text = "Settings";
    SettingsName->TextSize = -1;
    SettingsName->TextColor = DefaultDebugColor;
    SettingsName->Position = SIMPLEUI_CORE::Vector2{ 0.5, 0 };
    SettingsName->AnchorPosition = SIMPLEUI_CORE::Vector2{ 0.5, 0 };
    SettingsName->Size = SIMPLEUI_CORE::Vector2{ 0.8, 0.1 };
    SettingsName->TextAnchor = TextAnchorEnum::CENTER;
    SettingsName->BackgroundTransparency = 1;
    SettingsName->BackgroundColor = { 0,0,0,255 };
    SettingsName->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;

    TextLabel* AnimLabel = TextLabel::New(SettingsFrame);
    AnimLabel->Size = SIMPLEUI_CORE::Vector2{ 0.7, 0.2 };
    AnimLabel->BackgroundTransparency = 1;
    AnimLabel->BackgroundColor = { 0,0,0,255 };
    AnimLabel->Position = SIMPLEUI_CORE::Vector2{ 0, 0.1 };
    AnimLabel->Text = " Animations";
    AnimLabel->TextAnchor = TextAnchorEnum::W;
    AnimLabel->TextSize = -1;
    AnimLabel->TextColor = DefaultDebugColor;
    AnimLabel->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    AnimLabel->Name = "animLabel";

    TextLabel* AnimButton = TextLabel::New(SettingsFrame);
    AnimButton->Size = SIMPLEUI_CORE::Vector2{ 0.19, 0.15 };
    AnimButton->BackgroundColor = GetCurrentContext()->animations ? SIMPLEUI_CORE::Color{ 204, 255, 204, 255 } : SIMPLEUI_CORE::Color{ 255, 204, 204, 255 };
    AnimButton->Position = SIMPLEUI_CORE::Vector2{ 0.8, 0.125 };
    AnimButton->Text = GetCurrentContext()->animations ? " On " : " Off ";
    AnimButton->TextAnchor = TextAnchorEnum::W;
    AnimButton->TextSize = -1;
    AnimButton->TextColor = { 0,0,0,255 };
    AnimButton->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    AnimButton->Name = "animButton";
    AnimButton->Active = true;
    AnimButton->AddEvent(MOUSE_CLICK, [](Instance* t) {GetCurrentContext()->animations = !GetCurrentContext()->animations; }, MOUSE_LEFT);
    AnimButton->Roundness = 0.3;

    TextLabel* LGMlabel = TextLabel::New(SettingsFrame);
    LGMlabel->Size = SIMPLEUI_CORE::Vector2{ 0.7, 0.2 };
    LGMlabel->BackgroundTransparency = 1;
    LGMlabel->BackgroundColor = { 0,0,0,255 };
    LGMlabel->Position = SIMPLEUI_CORE::Vector2{ 0, 0.3 };
    LGMlabel->Text = " Low Graphics Mode";
    LGMlabel->TextAnchor = TextAnchorEnum::W;
    LGMlabel->TextSize = -1;
    LGMlabel->TextColor = DefaultDebugColor;
    LGMlabel->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    LGMlabel->Name = "LGMlabel";

    TextLabel* LGMbutton = TextLabel::New(SettingsFrame);
    LGMbutton->Size = SIMPLEUI_CORE::Vector2{ 0.19, 0.15 };
    LGMbutton->BackgroundColor = GetCurrentContext()->lowGraphicsMode ? SIMPLEUI_CORE::Color{ 204, 255, 204, 255 } : SIMPLEUI_CORE::Color{ 255, 204, 204, 255 };
    LGMbutton->Position = SIMPLEUI_CORE::Vector2{ 0.8, 0.325 };
    LGMbutton->Text = GetCurrentContext()->lowGraphicsMode ? " On " : " Off ";
    LGMbutton->TextAnchor = TextAnchorEnum::W;
    LGMbutton->TextSize = -1;
    LGMbutton->TextColor = { 0,0,0,255 };
    LGMbutton->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    LGMbutton->Name = "LGMbutton";
    LGMbutton->Active = true;
    LGMbutton->AddEvent(MOUSE_CLICK, [](Instance* t) {GetCurrentContext()->lowGraphicsMode = !GetCurrentContext()->lowGraphicsMode; }, MOUSE_LEFT);
    LGMbutton->Roundness = 0.3;

    TextLabel* FPSlabel = TextLabel::New(SettingsFrame);
    FPSlabel->Size = SIMPLEUI_CORE::Vector2{ 0.65, 0.2 };
    FPSlabel->BackgroundTransparency = 1;
    FPSlabel->BackgroundColor = { 0,0,0,255 };
    FPSlabel->Position = SIMPLEUI_CORE::Vector2{ 0, 0.5 };
    FPSlabel->Text = " FPS mode";
    FPSlabel->TextAnchor = TextAnchorEnum::W;
    FPSlabel->TextSize = -1;
    FPSlabel->TextColor = DefaultDebugColor;
    FPSlabel->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    FPSlabel->Name = "FPSlabel";

    Object2D* FPSframe = TextLabel::New(SettingsFrame);
    FPSframe->Size = SIMPLEUI_CORE::Vector2{ 0.3, 0.2 };
    FPSframe->BackgroundTransparency = 1;
    FPSframe->BackgroundColor = { 0,0,0,255 };
    FPSframe->Roundness = 0.3;
    FPSframe->Position = SIMPLEUI_CORE::Vector2{ 0.7, 0.5 };
    FPSframe->Name = "FPSlabel";

    TextLabel* FPSleft = TextLabel::New(FPSframe);
    FPSleft->Size = SIMPLEUI_CORE::Vector2{ 0.25, 0.6 };
    FPSleft->BackgroundTransparency = 1;
    FPSleft->BackgroundColor = { 0,0,0,255 };
    FPSleft->Position = SIMPLEUI_CORE::Vector2{ 0.0, 0.2 };
    FPSleft->Text = "<";
    FPSleft->TextAnchor = TextAnchorEnum::CENTER;
    FPSleft->TextSize = -1;
    FPSleft->TextColor = DefaultDebugColor;
    FPSleft->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    FPSleft->Name = "FPSleft";
    FPSleft->Active = true;
    FPSleft->AddEvent(MOUSE_CLICK, [](Instance* t) { GetCurrentContext()->currentFPSindex--; GetCurrentContext()->currentFPSindex += 4; GetCurrentContext()->currentFPSindex = GetCurrentContext()->currentFPSindex % 4; }, MOUSE_LEFT);

    TextLabel* FPSquantity = TextLabel::New(FPSframe);
    FPSquantity->Size = SIMPLEUI_CORE::Vector2{ 0.5, 1 };
    FPSquantity->BackgroundTransparency = 1;
    FPSquantity->BackgroundColor = { 0,0,0,255 };
    FPSquantity->Position = SIMPLEUI_CORE::Vector2{ 0.25, 0 };
    std::ostringstream st; st << " " << typeFPS[GetCurrentContext()->currentFPSindex] << " ";
    FPSquantity->Text = GetCurrentContext()->currentFPSindex == 2 ? "FULL" : ((GetCurrentContext()->currentFPSindex == 3) ? "V-SYNC" : st.str());
    FPSquantity->TextSize = -1;
    FPSquantity->TextColor = DefaultDebugColor;
    FPSquantity->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    FPSquantity->Name = "FPSquantity";

    TextLabel* FPSright = TextLabel::New(FPSframe);
    FPSright->Size = SIMPLEUI_CORE::Vector2{ 0.25, 0.6 };
    FPSright->BackgroundTransparency = 1;
    FPSright->BackgroundColor = { 0,0,0,255 };
    FPSright->Position = SIMPLEUI_CORE::Vector2{ 0.75, 0.2 };
    FPSright->Text = ">";
    FPSright->TextAnchor = TextAnchorEnum::CENTER;
    FPSright->TextSize = -1;
    FPSright->TextColor = DefaultDebugColor;
    FPSright->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    FPSright->Name = "FPSright";
    FPSright->Active = true;
    FPSright->AddEvent(MOUSE_CLICK, [](Instance* t) { GetCurrentContext()->currentFPSindex++; GetCurrentContext()->currentFPSindex += 4; GetCurrentContext()->currentFPSindex = GetCurrentContext()->currentFPSindex % 4; }, MOUSE_LEFT);

    TextLabel* Colorlabel = TextLabel::New(SettingsFrame);
    Colorlabel->Size = SIMPLEUI_CORE::Vector2{ 0.65, 0.2 };
    Colorlabel->BackgroundTransparency = 1;
    Colorlabel->BackgroundColor = { 0,0,0,255 };
    Colorlabel->Position = SIMPLEUI_CORE::Vector2{ 0, 0.7 };
    Colorlabel->Text = " Menu color";
    Colorlabel->TextAnchor = TextAnchorEnum::W;
    Colorlabel->TextSize = -1;
    Colorlabel->TextColor = DefaultDebugColor;
    Colorlabel->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    Colorlabel->Name = "Colorlabel";

    Object2D* Colorframe = TextLabel::New(SettingsFrame);
    Colorframe->Size = SIMPLEUI_CORE::Vector2{ 0.3, 0.2 };
    Colorframe->BackgroundTransparency = 1;
    Colorframe->BackgroundColor = { 0,0,0,255 };
    Colorframe->Roundness = 0.3;
    Colorframe->Position = SIMPLEUI_CORE::Vector2{ 0.7, 0.7 };
    Colorframe->Name = "Colorframe";

    TextLabel* Colorleft = TextLabel::New(Colorframe);
    Colorleft->Size = SIMPLEUI_CORE::Vector2{ 0.25, 0.6 };
    Colorleft->BackgroundTransparency = 1;
    Colorleft->BackgroundColor = { 0,0,0,255 };
    Colorleft->Position = SIMPLEUI_CORE::Vector2{ 0.0, 0.2 };
    Colorleft->Text = "<";
    Colorleft->TextAnchor = TextAnchorEnum::CENTER;
    Colorleft->TextSize = -1;
    Colorleft->TextColor = DefaultDebugColor;
    Colorleft->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    Colorleft->Name = "Colorleft";
    Colorleft->Active = true;
    Colorleft->AddEvent(MOUSE_CLICK, [](Instance* t) { GetCurrentContext()->currentColor--; GetCurrentContext()->currentColor += 9; GetCurrentContext()->currentColor = GetCurrentContext()->currentColor % 9; }, MOUSE_LEFT);

    Object2D* ColorBlock = TextLabel::New(Colorframe);
    ColorBlock->Size = SIMPLEUI_CORE::Vector2{ 0.5, 0.8 };
    ColorBlock->BackgroundColor = DefaultDebugColor;
    ColorBlock->Position = SIMPLEUI_CORE::Vector2{ 0.25, 0.1 };
    ColorBlock->Roundness = 0.3;
    ColorBlock->Name = "ColorBlock";

    TextLabel* Colorright = TextLabel::New(Colorframe);
    Colorright->Size = SIMPLEUI_CORE::Vector2{ 0.25, 0.6 };
    Colorright->BackgroundTransparency = 1;
    Colorright->BackgroundColor = { 0,0,0,255 };
    Colorright->Position = SIMPLEUI_CORE::Vector2{ 0.75, 0.2 };
    Colorright->Text = ">";
    Colorright->TextAnchor = TextAnchorEnum::CENTER;
    Colorright->TextSize = -1;
    Colorright->TextColor = DefaultDebugColor;
    Colorright->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;
    Colorright->Name = "Colorright";
    Colorright->Active = true;
    Colorright->AddEvent(MOUSE_CLICK, [](Instance* t) { GetCurrentContext()->currentColor++; GetCurrentContext()->currentColor += 9; GetCurrentContext()->currentColor = GetCurrentContext()->currentColor % 9; }, MOUSE_LEFT);

    /******************
    *       logs      *
    ******************/

    Object2D* LogsFrame = Object2D::New(GetCurrentContext()->debugMenu);
    LogsFrame->Size = SIMPLEUI_CORE::Vector2{ 0.4, 0.6 };
    LogsFrame->Position = SIMPLEUI_CORE::Vector2{ 0.04, 0.3 };
    LogsFrame->BackgroundTransparency = 0.2;
    LogsFrame->BackgroundColor = { 0,0,0,255 };
    LogsFrame->BorderColor = DefaultDebugColor;
    LogsFrame->BorderThickness = 3;
    LogsFrame->Name = "LogsFrame";

    TextLabel* LogsName = TextLabel::New(LogsFrame);
    LogsName->Name = "LogsName";
    LogsName->Text = "Logs";
    LogsName->TextSize = -1;
    LogsName->TextColor = DefaultDebugColor;
    LogsName->Position = SIMPLEUI_CORE::Vector2{ 0.5, 0 };
    LogsName->AnchorPosition = SIMPLEUI_CORE::Vector2{ 0.5, 0 };
    LogsName->Size = SIMPLEUI_CORE::Vector2{ 0.8, 0.055 };
    LogsName->TextAnchor = TextAnchorEnum::CENTER;
    LogsName->BackgroundTransparency = 1;
    LogsName->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;

    GetCurrentContext()->console = ScrollFrame::New(LogsFrame);
    GetCurrentContext()->console->BackgroundColor = { 0,0,0,255 };
    GetCurrentContext()->console->BackgroundTransparency = 0.1;
    GetCurrentContext()->console->BorderThickness = 3;
    GetCurrentContext()->console->BorderColor = DefaultDebugColor;
    GetCurrentContext()->console->Size = SIMPLEUI_CORE::Vector2{ 1, 0.93 };
    GetCurrentContext()->console->Position = SIMPLEUI_CORE::Vector2{ 0, 0.07 };
    GetCurrentContext()->console->SliderColor = { 255,255,255,255 };
    GetCurrentContext()->console->Name = "consoleLogs";
    GetCurrentContext()->console->Active = true;
    Print("Debug inited");
    for (int i = 0; i < GetCurrentContext()->textQueue.size(); i++) {
        Print(GetCurrentContext()->textQueue[i]);
    }
    GetCurrentContext()->textQueue.clear();

    /********************
    * Objects hierarchy *
    ********************/

    GetCurrentContext()->treeFrame = Object2D::New(GetCurrentContext()->debugMenu);
    GetCurrentContext()->treeFrame->Size = SIMPLEUI_CORE::Vector2{ 0.49, 0.87 };
    GetCurrentContext()->treeFrame->Position = SIMPLEUI_CORE::Vector2{ 0.47, 0.03 };
    GetCurrentContext()->treeFrame->BackgroundTransparency = 0.2;
    GetCurrentContext()->treeFrame->BackgroundColor = { 0,0,0,255 };
    GetCurrentContext()->treeFrame->BorderColor = DefaultDebugColor;
    GetCurrentContext()->treeFrame->BorderThickness = 3;
    GetCurrentContext()->treeFrame->Name = "treeFrame";
    GetCurrentContext()->treeFrame->Active = true;

    TextLabel* treeName = TextLabel::New(GetCurrentContext()->treeFrame);
    treeName->Name = "treeName";
    treeName->Text = "Objects hierarchy";
    treeName->TextSize = -1;
    treeName->TextColor = DefaultDebugColor;
    treeName->Position = SIMPLEUI_CORE::Vector2{ 0.5, 0 };
    treeName->AnchorPosition = SIMPLEUI_CORE::Vector2{ 0.5, 0 };
    treeName->Size = SIMPLEUI_CORE::Vector2{ 0.8, 0.055 };
    treeName->TextAnchor = TextAnchorEnum::CENTER;
    treeName->BackgroundTransparency = 1;
    treeName->FontFace = GetCurrentContext()->DEBUG_MENU_FONT_NAME;

    Object2D* manageMenu = Object2D::New(GetCurrentContext()->treeFrame);
    manageMenu->Name = "manageMenu";
    manageMenu->Position = SIMPLEUI_CORE::Vector2{ 0, 0.06 };
    manageMenu->Size = SIMPLEUI_CORE::Vector2{ 1, 0.05 };
    manageMenu->BorderThickness = 3;
    manageMenu->BackgroundTransparency = 1;
    manageMenu->BorderColor = DefaultDebugColor;

    ScrollFrame* way = ScrollFrame::New(manageMenu);
    way->Name = "directory";
    way->BackgroundTransparency = 1;
    way->Position = SIMPLEUI_CORE::Vector2{ 0, 0 };
    way->Size = SIMPLEUI_CORE::Vector2{ 1, 1 };
    way->Direction = 'X';
    way->SliderColor = { 255,255,255,255 };

    ScrollFrame* treeScroll = ScrollFrame::New(GetCurrentContext()->treeFrame);
    treeScroll->Name = "treeScroll";
    treeScroll->Position = SIMPLEUI_CORE::Vector2{ 0, 0.12 };
    treeScroll->Size = SIMPLEUI_CORE::Vector2{ 0.5, 0.88 };
    treeScroll->BackgroundTransparency = 1;
    treeScroll->SliderColor = { 255,255,255,255 };
    treeScroll->ScrollSpeed = 0.2;

    /********************
    *  Events Handler   *
    ********************/

    SafeChangedSignal<int>::New(GetCurrentContext()->debugMenu, GetCurrentContext()->currentColor, [treeScroll, way, manageMenu, treeName, LogsName, LogsFrame, lowerName, Colorright, ColorBlock, Colorleft, Colorlabel, FPSright, FPSquantity, FPSleft, FPSlabel, LGMlabel, AnimLabel, SettingsName, SettingsFrame]() {
        int currentColor = GetCurrentContext()->currentColor;

        Colorright->TextColor = typeColor[currentColor];
        ColorBlock->BackgroundColor = typeColor[currentColor];
        Colorleft->TextColor = typeColor[currentColor];
        Colorlabel->TextColor = typeColor[currentColor];
        FPSright->TextColor = typeColor[currentColor];
        FPSquantity->TextColor = typeColor[currentColor];
        FPSleft->TextColor = typeColor[currentColor];
        FPSlabel->TextColor = typeColor[currentColor];
        LGMlabel->TextColor = typeColor[currentColor];
        AnimLabel->TextColor = typeColor[currentColor];
        SettingsName->TextColor = typeColor[currentColor];
        SettingsFrame->BorderColor = typeColor[currentColor];
        lowerName->TextColor = typeColor[currentColor];
        GetCurrentContext()->debugMenu->BackgroundColor = typeColor[currentColor];
        GetCurrentContext()->console->BorderColor = typeColor[currentColor];
        LogsFrame->BorderColor = typeColor[currentColor];
        LogsName->TextColor = typeColor[currentColor];
        GetCurrentContext()->treeFrame->BorderColor = typeColor[currentColor];
        treeName->TextColor = typeColor[currentColor];
        manageMenu->BorderColor = typeColor[currentColor];
        for (Instance* obj : GetCurrentContext()->console->Children) {
            if (obj->Class == TEXTLABEL) {
                TextLabel* t = static_cast<TextLabel*>(obj);
                if (t) {
                    t->TextColor = typeColor[currentColor];
                }
            }
        }
        for (Instance* obj : way->Children) {
            if (obj->Class == TEXTLABEL) {
                TextLabel* t = static_cast<TextLabel*>(obj);
                if (t) {
                    t->TextColor = typeColor[currentColor];
                }
            }
        }
        for (Instance* obj : treeScroll->Children) {
            if (obj->Class == TEXTLABEL) {
                TextLabel* t = static_cast<TextLabel*>(obj);
                if (t) {
                    t->TextColor = typeColor[currentColor];
                }
            }
        }
    });

    SafeChangedSignal<int>::New(GetCurrentContext()->debugMenu, GetCurrentContext()->currentFPSindex, [FPSquantity]() { SIMPLEUI_CORE::SetTargetFPS(getCurrentMaxFPS()); std::ostringstream s; s << " " << typeFPS[GetCurrentContext()->currentFPSindex] << " "; FPSquantity->Text = GetCurrentContext()->currentFPSindex == 2 ? "FULL" : ((GetCurrentContext()->currentFPSindex == 3) ? "V-SYNC" : s.str()); });
    SafeChangedSignal<bool>::New(GetCurrentContext()->debugMenu, GetCurrentContext()->animations, [AnimButton]() { AnimButton->BackgroundColor = GetCurrentContext()->animations ? SIMPLEUI_CORE::Color{ 204, 255, 204, 255 } : SIMPLEUI_CORE::Color{ 255, 204, 204, 255 }; AnimButton->Text = GetCurrentContext()->animations ? " On " : " Off ";});
    SafeChangedSignal<bool>::New(GetCurrentContext()->debugMenu, GetCurrentContext()->lowGraphicsMode, [LGMbutton]() { LGMbutton->BackgroundColor = GetCurrentContext()->lowGraphicsMode ? SIMPLEUI_CORE::Color{ 204, 255, 204, 255 } : SIMPLEUI_CORE::Color{ 255, 204, 204, 255 }; LGMbutton->Text = GetCurrentContext()->lowGraphicsMode ? " On " : " Off "; });

    SafeChangedSignal<Instance*>::New(GetCurrentContext()->debugMenu, GetCurrentContext()->currentInstance, [way, treeScroll]() {
        way->DeleteAllChildren();
        treeScroll->DeleteAllChildren();

        if (GetCurrentContext()->currentInstance) {
            Instance* obj = GetCurrentContext()->currentInstance;
            GetCurrentContext()->objects.clear();
            while (obj != nullptr) {
                GetCurrentContext()->objects.push_back(obj);

                obj = obj->Parent;
            }

            for (int i = GetCurrentContext()->objects.size() - 1; i >= 0; i--) {
                TextLabel* element = TextLabel::New(way);
                element->Name = GetCurrentContext()->objects[i]->Name;
                element->BackgroundTransparency = 1;
                element->TextColor = typeColor[GetCurrentContext()->currentColor];
                element->Position = SIMPLEUI_CORE::Vector2{ (GetCurrentContext()->objects.size() - i - 1) * 0.25f, 0 };
                element->Size = SIMPLEUI_CORE::Vector2{ 0.2, 0.9 };
                element->Text = GetCurrentContext()->objects[i]->Name;
                element->Active = true;

                if (i != 0) {
                    TextLabel* element2 = TextLabel::New(way);
                    element2->Name = ">";
                    element2->BackgroundTransparency = 1;
                    element2->TextColor = typeColor[GetCurrentContext()->currentColor];
                    element2->Position = SIMPLEUI_CORE::Vector2{ (GetCurrentContext()->objects.size() - i - 1) * 0.25f + 0.2f , 0 };
                    element2->Size = SIMPLEUI_CORE::Vector2{ 0.05, 0.9 };
                    element2->Text = ">";
                }

                element->AddEvent(MOUSE_CLICK, [i](Instance* t) { GetCurrentContext()->currentInstance = GetCurrentContext()->objects[i]; }, MOUSE_LEFT);
            }

            way->CanvasSize.x = GetCurrentContext()->objects.size() * 0.25 - 0.05;
            way->CanvasPosition.x = way->CanvasSize.x;

            GetCurrentContext()->objects2.clear();

            bool dec = false;

            for (int i = 0; i < GetCurrentContext()->currentInstance->Children.size(); i++) {
                if (GetCurrentContext()->currentInstance->Children[i]->Name == "debugMenu") { dec = true; continue; }
                GetCurrentContext()->objects2.push_back(GetCurrentContext()->currentInstance->Children[i]);
                TextLabel* element = TextLabel::New(treeScroll);
                element->Name = GetCurrentContext()->currentInstance->Children[i]->Name;
                element->BackgroundTransparency = 1;
                element->TextColor = typeColor[GetCurrentContext()->currentColor];
                element->Position = { 0, (i - dec) * 0.05f };
                element->Size = { 1, 0.05 };
                std::ostringstream pupupupu; pupupupu << " > " << GetCurrentContext()->currentInstance->Children[i]->Name;
                element->Text = pupupupu.str();
                element->Active = true;
                element->TextAnchor = TextAnchorEnum::W;
                element->AddEvent(MOUSE_CLICK, [i, dec](Instance* t) { GetCurrentContext()->currentInstance = GetCurrentContext()->objects2[i - dec]; }, MOUSE_LEFT);
            }

            treeScroll->CanvasSize.y = (GetCurrentContext()->currentInstance->Children.size() - dec) * 0.05;
            treeScroll->CanvasPosition.y = 0;
        }
    });
    GetCurrentContext()->currentInstance = GetRoot();
}

void SIMPLEUI_DEBUG::ToggleDebug() {
    if (!GetCurrentContext()->debugMenu) {
        initDebug();
    }

    GetCurrentContext()->debugMenu->Visible = !GetCurrentContext()->debugMenu->Visible;
}


//!////////////////////////////////////////////////////////////
//!              SIMPLEUI INIT PART                          //
//!////////////////////////////////////////////////////////////

#ifdef SIMPLEUI_TEST

#define SUI_CHECK(expr) \
    do { if (!(expr)) { SUI_LOG(SIMPLEUI_LOG::Error, "check failed: " #expr " at " << __FILE__ << ":" << __LINE__); std::abort(); } } while (0)

// I will add tests after creating documentation
void SUI_TestSystems() {
    SUI_LOG(SIMPLEUI_LOG::Info, "All tests were completed successfully");
}

#endif

void SetSimpleUIContext(int contextID) {
    std::lock_guard<std::mutex> lk(_contextManagementMutex);

    auto it = _simpleUIContexts.find(contextID);
    if (it != _simpleUIContexts.end()) {
        _currentSimpleUIContextPointer = it->second;
        SIMPLEUI_CORE::SetCoreContext(it->second->CoreContextID);
        return;
    }

    SUI_LOG(SIMPLEUI_LOG::Warn, "No context with id " << contextID);
}

SIMPLEUI_CONTEXT* GetCurrentContext() {
    if (!_currentSimpleUIContextPointer) {
        SUI_LOG(SIMPLEUI_LOG::Warn, "Current context was nullptr");
    }

    return _currentSimpleUIContextPointer;
}

int CreateSimpleUIContext() {
    std::lock_guard<std::mutex> lk(_contextManagementMutex);

    int id = _currentIncrementalSimpleUIContextID.load(std::memory_order_acquire);
    _currentIncrementalSimpleUIContextID.store(_currentIncrementalSimpleUIContextID + 1, std::memory_order_release);
    SIMPLEUI_CONTEXT* ctx = new SIMPLEUI_CONTEXT(id);
    _simpleUIContexts.insert({id, ctx});
    return id;
}

void DeleteSimpleUIContext(int contextID) {
    std::lock_guard<std::mutex> lk(_contextManagementMutex);

    auto it = _simpleUIContexts.find(contextID);
    if (it != _simpleUIContexts.end()) {
        SIMPLEUI_CONTEXT * c = it->second;
        delete it->second;
        if (c == _currentSimpleUIContextPointer) _currentSimpleUIContextPointer = nullptr;
        _simpleUIContexts.erase(it);
    }
}

bool SUI_InitNewWindow(Instance* StartInstance, WindowData windowData, const char* name, const char* iconName, unsigned int flags) {
    #ifdef SIMPLEUI_TEST
        SUI_TestSystems();
    #endif
    
    if (!StartInstance) {
		SUI_LOG(SIMPLEUI_LOG::Error, "start() requires root object and creating scene from root (use GetRoot())");
		return false;
	}

	SIMPLEUI_CORE::SetConfigFlags(flags);

	GetCurrentContext()->winWidth = windowData.width;
	GetCurrentContext()->winHeight = windowData.height;

	SIMPLEUI_CORE::InitWindow(windowData.width, windowData.height, name);

	if (!SIMPLEUI_CORE::IsWindowReady()) {
		SUI_LOG(SIMPLEUI_LOG::Error, "InitWindow failed");
		return false;
	}

	if (GetCurrentContext()->windowMinimalSize.x != 0 and GetCurrentContext()->windowMinimalSize.y != 0) {
		SIMPLEUI_CORE::SetWindowMinSize(GetCurrentContext()->windowMinimalSize.x, GetCurrentContext()->windowMinimalSize.y);
	}

	int targetFPS = windowData.FramerateCap;

	if (targetFPS <= 0) {
		int mon = SIMPLEUI_CORE::GetCurrentMonitor();
		targetFPS = SIMPLEUI_CORE::GetMonitorRefreshRate(mon);
	}

	SIMPLEUI_CORE::SetTargetFPS(targetFPS);

	if (iconName and *iconName) {
		SIMPLEUI_CORE::Image z = SIMPLEUI_CORE::LoadImage(iconName);
		if (z.data) {
			SIMPLEUI_CORE::SetWindowIcon(z);
			SIMPLEUI_CORE::UnloadImage(z);
		}
	} 

	return true;
}

void SUI_LoadPendings() {
	CreateFont(GetCurrentContext()->BASIC_FONT_NAME, "Fonts/InterRegular.ttf", 60); // Basic Font 1
	CreateFont(GetCurrentContext()->DEBUG_MENU_FONT_NAME, "Fonts/RobotoMono.ttf", 35); // Basic Font 2

	if (GetCurrentContext()->FontsIndexes.find(GetCurrentContext()->BASIC_FONT_NAME) == GetCurrentContext()->FontsIndexes.end()) {
		SIMPLEUI_THROW_WITH_INFO("default font not found, expected Fonts/InterRegular.ttf beside the executable", __LINE__, __FILE__);
	}

	if (GetCurrentContext()->FontsIndexes.find(GetCurrentContext()->DEBUG_MENU_FONT_NAME) == GetCurrentContext()->FontsIndexes.end()) {
		SIMPLEUI_THROW_WITH_INFO("default font not found, expected Fonts/RobotoMono.ttf beside the executable", __LINE__, __FILE__);
	}

	GetCurrentContext()->rectangleRoundnessShader = LoadNewShaderFromMemory(SIMPLEUI_SHADER::GetVert(), SIMPLEUI_SHADER::GetFrag());

	for (auto& tup : GetCurrentContext()->queuedFonts) {
		CreateFont(std::get<0>(tup), std::get<1>(tup), std::get<2>(tup));
	}
	GetCurrentContext()->queuedFonts.clear();
	
	for (auto& tup : GetCurrentContext()->queuedFontsV) {
		CreateFont(std::get<0>(tup), std::get<1>(tup), std::get<2>(tup));
	}
	GetCurrentContext()->queuedFontsV.clear();

	for (auto& pair : GetCurrentContext()->pendingImages) {
		AtlasTexture tex = LoadTextureOnAtlas(pair.second, true);
		GetCurrentContext()->loadedImages.insert({ pair.first, {pair.second, tex} });
	}
	GetCurrentContext()->pendingImages.clear();
}

void SUI_RenderFrame(Instance* StartInstance) {
	if (GetCurrentContext()->changeWindowSizeB) {
		SIMPLEUI_CORE::SetWindowSize(GetCurrentContext()->changeWindowSize.x, GetCurrentContext()->changeWindowSize.y);
		GetCurrentContext()->changeWindowSizeB = false;
	}

	GetCurrentContext()->mouseOnWindow = SIMPLEUI_CORE::IsCursorOnWindow();

	if (SIMPLEUI_CORE::IsWindowReady()) {
		if (GetCurrentContext()->previousWinSize.x != GetCurrentContext()->winWidth or GetCurrentContext()->previousWinSize.y != GetCurrentContext()->winHeight) {
			GetCurrentContext()->windowSizeChanged = true;
			GetCurrentContext()->previousWinSize = { (float)GetCurrentContext()->winWidth, (float)GetCurrentContext()->winHeight };
		}
	}
    GetCurrentContext()->winWidth = SIMPLEUI_CORE::GetWindowWidth(); GetCurrentContext()->winHeight = SIMPLEUI_CORE::GetWindowHeight();

	GetCurrentContext()->UpdateSignals();
	GetCurrentContext()->DeltaTime = SIMPLEUI_CORE::GetFrameTime();
	Animate::UpdateAnimations(GetCurrentContext()->DeltaTime);
	Tasks::UpdateTasks(GetCurrentContext()->DeltaTime);

	GetCurrentContext()->acc += GetCurrentContext()->DeltaTime;
	GetCurrentContext()->frames++;
	if (GetCurrentContext()->acc >= 0.1) {
		GetCurrentContext()->accurateFPS = (long)(GetCurrentContext()->frames / GetCurrentContext()->acc + 0.5);
		GetCurrentContext()->acc = 0;
		GetCurrentContext()->frames = 0;
	}

	if ((GetCurrentContext()->previousMousePosition.x != GetCurrentContext()->mousePosition.x or GetCurrentContext()->previousMousePosition.y != GetCurrentContext()->mousePosition.y or GetCurrentContext()->sceneDirty)) {
		GetCurrentContext()->previousMousePosition = GetCurrentContext()->mousePosition;
		UpdateHigher(StartInstance);
	}

	GetCurrentContext()->mousePosition = SIMPLEUI_CORE::GetMousePosition();

	if (IsKeyPressed(KEY_F1) and GetCurrentContext()->ALLOW_FPS) { SIMPLEUI_DEBUG::ToggleFPS(); }
	if (IsKeyPressed(KEY_F2) and GetCurrentContext()->ALLOW_DEBUG) { SIMPLEUI_DEBUG::ToggleDebug(); }
	if (IsKeyPressed(KEY_F3) and GetCurrentContext()->ALLOW_FPS) { SUI_LOG(SIMPLEUI_LOG::Info, GetCurrentContext()->accurateFPS); }
	if (IsKeyPressed(KEY_F4) and GetCurrentContext()->ALLOW_FPS) { SIMPLEUI_DEBUG::ToggleFrameTimeGraph(); }

	GetCurrentContext()->framesSinceStart += 1;

	DrawFrame(StartInstance);

	GetCurrentContext()->clips.clear();

	if (GetCurrentContext()->fpsVisible) {
		SIMPLEUI_DEBUG::updateGraph();
	}

	for (auto& [ptr, id, t, f, m] : GetCurrentContext()->EventToAdd) {
		ptr->events.push_back({ id, t, f, m });

		if (t == EventType::TICK) {
			Instance* asc = ptr->FindFirstAncestorOfClass(SCROLLFRAME);

			if (asc) {
				static_cast<ScrollFrame*>(asc)->UpdateObjectTickState(ptr);
			}
		}
	}
	GetCurrentContext()->EventToAdd.clear();

	for (auto& [ptr, id] : GetCurrentContext()->EventToRemove) {
		if (id >= 0 and id <= ptr->currentEventID) {
			int z = 0;
			for (auto& [i, t, __, ___] : ptr->events) {
				if (i == id) {
					ptr->events.erase(ptr->events.begin() + z);

					if (t == EventType::TICK) {
						Instance* asc = ptr->FindFirstAncestorOfClass(SCROLLFRAME);

						if (asc) {
							static_cast<ScrollFrame*>(asc)->UpdateObjectTickState(ptr);
						}
					}

					break;
				}

				z++;
			}
		}
	}
	GetCurrentContext()->EventToRemove.clear();

	for (IChangedSignal* s : GetCurrentContext()->SignalsToDelete) {
		SafeChangedSignal<int>* sig = dynamic_cast<SafeChangedSignal<int>*>(s);

		if (sig) {
			auto it = GetCurrentContext()->SafeActiveSignals.find(sig->LinkedTo);
			if (it != GetCurrentContext()->SafeActiveSignals.end()) {
				for (int i = 0; i < it->second.size(); i++) {
					if (it->second[i] == s) {
						it->second.erase(it->second.begin()+i);
						
						if (it->second.empty()) {
							GetCurrentContext()->SafeActiveSignals.erase(it);
						}
						
						break;
					}
				}
			}
		}

		auto z = find(GetCurrentContext()->ActiveSignals.begin(), GetCurrentContext()->ActiveSignals.end(), s);
		if (z != GetCurrentContext()->ActiveSignals.end()) GetCurrentContext()->ActiveSignals.erase(z);
		delete s;
	}
	GetCurrentContext()->SignalsToDelete.clear();

    for (auto it = GetCurrentContext()->AtlasesToDelete.begin(); it != GetCurrentContext()->AtlasesToDelete.end();) {
        Atlas* a = *it;
        
        a->secondsBeforeDeleting -= GetCurrentContext()->DeltaTime;
        if (a->secondsBeforeDeleting <= 0) {
            it = GetCurrentContext()->AtlasesToDelete.erase(it);
            delete a;
        } else it++;
    }

	GetCurrentContext()->CollectDeadObjects();

	GetCurrentContext()->windowSizeChanged = false;
}

void SUI_CleanUp() {
	if (GetRoot()) {
		GetRoot()->DeleteAllChildren();
	}

	GetCurrentContext()->CollectDeadObjects();

	for (auto& pair : GetCurrentContext()->loadedImages) {
		SIMPLEUI_CORE::UnloadImage(pair.second.first);
		UnloadTextureFromAtlas(pair.second.second);
	}
	GetCurrentContext()->loadedImages.clear();

    for (auto& [id, grad] : GetCurrentContext()->gradients) {
        delete grad;
    }
    GetCurrentContext()->gradients.clear();

    while (!GetCurrentContext()->AtlasArray.empty()) {
        delete GetCurrentContext()->AtlasArray[0];
    }
    GetCurrentContext()->AtlasesToDelete.clear();
    GetCurrentContext()->GlyphAtlas = nullptr;
    if (GetCurrentContext()->atlasScratch.id) {
        SIMPLEUI_CORE::UnloadRenderTexture(GetCurrentContext()->atlasScratch);
    }

	GetCurrentContext()->Fonts.clear();
	GetCurrentContext()->GlyphAtlas = nullptr;

	if (glIsProgram(GetCurrentContext()->rectangleRoundnessShader)) UnloadShader(GetCurrentContext()->rectangleRoundnessShader);

	GetCurrentContext()->deletedObjectsByID.clear();
	GetCurrentContext()->deletedObjectsByID.push_back(0);
	GetCurrentContext()->atlasTextureId = 1;
	GetCurrentContext()->currentUniqueObjectID = 1;
	GetCurrentContext()->framesSinceStart = 0;
	GetCurrentContext()->updateStaticShader = true;

	GetCurrentContext()->fpsVisible = false;
	GetCurrentContext()->labelFPS = nullptr;
	GetCurrentContext()->background = nullptr;
	#ifndef EXCLUDE_SIMPLEUI_EXTENSION
		GetCurrentContext()->msGRAPH = nullptr;
		GetCurrentContext()->msSEQ = -1;
	#endif

	GetCurrentContext()->msBuffer.clear();
	GetCurrentContext()->textQueue.clear();
	GetCurrentContext()->console = nullptr;
	GetCurrentContext()->debugMenu = nullptr;
	GetCurrentContext()->treeFrame = nullptr;
	GetCurrentContext()->currentInstance = nullptr;

	#ifdef GLES30
		if (RectGPU::clipTex) {
			if (glIsTexture(RectGPU::clipTex)) glDeleteTextures(1, &RectGPU::clipTex);
   			RectGPU::clipTex = 0;
		}
	#endif

    RectGPU::Release();
}

void SUI_RenderLoop(Instance* StartInstance) {
    while (GetCurrentContext()->programRunning and !SIMPLEUI_CORE::WindowShouldClose()) {
        const bool visible = SIMPLEUI_CORE::IsWindowVisible();
        const bool focused = SIMPLEUI_CORE::IsWindowFocused();

        const bool shouldSkipRender =
            (GetCurrentContext()->rcondition == WaitEventCondition::SKIP_NOT_VISIBLE and !visible) or
            (GetCurrentContext()->rcondition == WaitEventCondition::SKIP_UNFOCUSED and !focused);

        if (shouldSkipRender and GetCurrentContext()->oneTimeNow) {
            GetCurrentContext()->oneTimeNow = false;
            GetCurrentContext()->oneTimeFocused = true;
        }

        if (!shouldSkipRender and GetCurrentContext()->oneTimeFocused) {
            GetCurrentContext()->oneTimeFocused = false;
        }

        if (shouldSkipRender and !GetCurrentContext()->renderAlways and !GetCurrentContext()->oneTimeFocused) {
            SIMPLEUI_CORE::WaitForEvent(100);
            continue;
        }

        SUI_RenderFrame(StartInstance);
    }
}

void StartNewWindow(Instance* StartInstance, WindowData windowData, const char* name, const char* iconName, unsigned int flags) {
	SetConsoleUTF8();

	bool inited = SUI_InitNewWindow(StartInstance, windowData, name, iconName, flags);

	if (!inited) {
		return;
	}

	SUI_LoadPendings();
	SUI_RenderLoop(StartInstance);
	SUI_CleanUp();

	SIMPLEUI_CORE::CloseWindow();
}

void StartInCurrentWindow(Instance* StartInstance) {
    #ifdef SIMPLEUI_TEST
        SUI_TestSystems();
    #endif

	SetConsoleUTF8();

	if (!SIMPLEUI_CORE::IsWindowReady()) {
		SUI_LOG(SIMPLEUI_LOG::Error, "Window not inited. Start declined");
		return;
	}

	SUI_LoadPendings();
	SUI_RenderLoop(StartInstance);
	SUI_CleanUp();
}

bool SUI_InitEmbedded(SDL_Window* hostWindow, int width, int height, GLADloadfunc glLoader) {
    #ifdef SIMPLEUI_TEST
        SUI_TestSystems();
    #endif
    
    SIMPLEUI_CORE::Context& ctx = *SIMPLEUI_CORE::GetCurrentCoreContext();

	if (ctx.windowReady) {
		return true;
	}

	ctx.window = hostWindow;
	ctx.glContext = nullptr;
	ctx.ownsWindow = false;

	if (!glCreateProgram) {
		GLADloadfunc loader = glLoader ? glLoader : (GLADloadfunc)SDL_GL_GetProcAddress;
		if (!SUI_GLAD_LOAD(loader)) {
			SUI_LOG(SIMPLEUI_LOG::Error, "SUI_GLAD_LOAD failed\n");
			return false;
		}
	}

	if (hostWindow and (width <= 0 or height <= 0)) {
		SDL_GetWindowSize(hostWindow, &width, &height);
	}

	SIMPLEUI_CORE::GLStateBackup backup = SIMPLEUI_CORE::SaveGLState();

	if (!SIMPLEUI_CORE::InitCore(width, height)) {
		SIMPLEUI_CORE::RestoreGLState(backup);
		SIMPLEUI_CORE::DestroyGLResources();
		ctx.window = nullptr;
		return false;
	}

	SIMPLEUI_CORE::CoreResize(width, height);
	SIMPLEUI_CORE::RestoreGLState(backup);

	if (hostWindow) {
		ctx.cursorOnWindow = (SDL_GetWindowFlags(hostWindow) & SDL_WINDOW_MOUSE_FOCUS) != 0;
	}

	ctx.lastFrameTimeNS = SDL_GetTicksNS();
	ctx.frameTime = 0.0f;
	ctx.shouldClose = false;
	ctx.windowReady = true;

	SUI_LoadPendings();

	return true;
}

void SUI_ShutdownEmbedded() {
	SIMPLEUI_CORE::Context& ctx = *SIMPLEUI_CORE::GetCurrentCoreContext();

	SUI_CleanUp();
	SIMPLEUI_CORE::DestroyGLResources();

	if (ctx.activeCursor) {
		SDL_DestroyCursor(ctx.activeCursor);
		ctx.activeCursor = nullptr;
	}

	ctx.window = nullptr;
	ctx.windowReady = false;
}

void SetConsoleUTF8() {
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    #endif
}

void AwakeRender(int contextID) {
    SIMPLEUI_CONTEXT* ctx = nullptr;

    if (contextID < 0) {
        ctx = GetCurrentContext();
    } else {
        std::lock_guard<std::mutex> lk(_contextManagementMutex);

        auto it = _simpleUIContexts.find(contextID);
        if (it != _simpleUIContexts.end()) ctx = it->second;
    }

    if (ctx) {
        SDL_Event e{};
        e.type = SDL_RegisterEvents(1);

        std::lock_guard<std::mutex> lk(SIMPLEUI_CORE::_contextCoreManagementMutex);
        auto it = SIMPLEUI_CORE::_CoreContexts.find(ctx->CoreContextID);
        if (it != SIMPLEUI_CORE::_CoreContexts.end()) SIMPLEUI_CORE::PushEvent(it->second, e);

        ctx->renderAlways = true;
    }
}

void OneTimeAwakeRender(int contextID) {
    SIMPLEUI_CONTEXT* ctx = nullptr;

    if (contextID < 0) {
        ctx = GetCurrentContext();
    } else {
        std::lock_guard<std::mutex> lk(_contextManagementMutex);

        auto it = _simpleUIContexts.find(contextID);
        if (it != _simpleUIContexts.end()) ctx = it->second;
    }

    if (ctx) {
        SDL_Event e{};
        e.type = SDL_RegisterEvents(1);

        std::lock_guard<std::mutex> lk(SIMPLEUI_CORE::_contextCoreManagementMutex);
        auto it = SIMPLEUI_CORE::_CoreContexts.find(ctx->CoreContextID);
        if (it != SIMPLEUI_CORE::_CoreContexts.end()) SIMPLEUI_CORE::PushEvent(it->second, e);

        ctx->oneTimeNow = true;
    }
}

void SleepRender(int contextID) {
    SIMPLEUI_CONTEXT* ctx = nullptr;

    if (contextID < 0) {
        ctx = GetCurrentContext();
    } else {
        std::lock_guard<std::mutex> lk(_contextManagementMutex);

        auto it = _simpleUIContexts.find(contextID);
        if (it != _simpleUIContexts.end()) ctx = it->second;
    }

    if (ctx) {
        ctx->renderAlways = false;
        ctx->oneTimeNow = false;
    }
}