#include <SUIcore.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace SIMPLEUI_CORE {

void SetCoreContext(int contextID) {
    std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);

    auto it = _CoreContexts.find(contextID);
    if (it != _CoreContexts.end()) {
        _currentCoreContextPointer = it->second;
        return;
    }
}

Context* GetCurrentCoreContext() {
    return _currentCoreContextPointer;
}

int CreateCoreContext() {
    std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);

    int id = _currentIncrementalCoreContextID.load(std::memory_order_acquire);
    _currentIncrementalCoreContextID.store(_currentIncrementalCoreContextID + 1, std::memory_order_release);
    Context* ctx = new Context;
    _CoreContexts.insert({id, ctx});
    return id;
}

void DeleteCoreContext(int contextID) {
    std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);
    
    auto it = _CoreContexts.find(contextID);
    if (it != _CoreContexts.end()) {
        if (it->second == _currentCoreContextPointer) _currentCoreContextPointer = nullptr;
        delete it->second;
        _CoreContexts.erase(it);
    }
}

void OrthoYDown(float* m, float w, float h) {
    std::memset(m, 0, 16 * sizeof(float));
    m[0] = 2.0f / w;
    m[5] = -2.0f / h;
    m[10] = -1.0f;
    m[12] = -1.0f;
    m[13] = 1.0f;
    m[15] = 1.0f;
}

void OrthoYUp(float* m, float w, float h) {
    std::memset(m, 0, 16 * sizeof(float));
    m[0] = 2.0f / w;
    m[5] = 2.0f / h;
    m[10] = -1.0f;
    m[12] = -1.0f;
    m[13] = -1.0f;
    m[15] = 1.0f;
}

const std::string& AssetBasePath() {
    static const std::string p = [] {
        const char* b = SDL_GetBasePath();
        return std::string(b ? b : "");
    }();
    return p;
}

bool IsAbsolutePath(const std::string& p) {
    return !p.empty() and (p[0] == '/' or p[0] == '\\' or (p.size() > 1 and p[1] == ':'));
}

bool ReadAsset(const std::string& path, std::vector<unsigned char>& out) {
    auto tryLoad = [&out](const std::string& full) {
        size_t size = 0;
        void* data = SDL_LoadFile(full.c_str(), &size);
        if (!data) return false;
        out.assign(static_cast<unsigned char*>(data), static_cast<unsigned char*>(data) + size);
        SDL_free(data);
        return true;
    };

#ifndef SDL_PLATFORM_ANDROID
    if (!IsAbsolutePath(path) and !AssetBasePath().empty()) {
        if (tryLoad(AssetBasePath() + path)) return true;
    }
#endif
    return tryLoad(path);
}

Image GenImageFromBytes(const void* bytes, int w, int h, int channels) {
    Image img = { nullptr, w, h };
    size_t n = (size_t)w * h;
    uint8_t* out = (uint8_t*)std::malloc(n * 4);
    const uint8_t* in = (const uint8_t*)bytes;

    for (size_t i = 0; i < n; i++) {
        if (channels == 4) {
            std::memcpy(out + i * 4, in + i * 4, 4);
        } else if (channels == 3) {
            out[i * 4 + 0] = in[i * 3 + 0];
            out[i * 4 + 1] = in[i * 3 + 1];
            out[i * 4 + 2] = in[i * 3 + 2];
            out[i * 4 + 3] = 255;
        } else {
            out[i * 4 + 0] = out[i * 4 + 1] = out[i * 4 + 2] = in[i];
            out[i * 4 + 3] = 255;
        }
    }

    img.data = out;
    return img;
}

Image GenImageColor(int w, int h, Color c) {
    Image img = { std::malloc((size_t)w * h * 4), w, h };
    uint32_t px;
    std::memcpy(&px, &c, 4);
    uint32_t* p = (uint32_t*)img.data;
    for (size_t i = 0; i < (size_t)w * h; i++) p[i] = px;
    return img;
}

bool ImageTypeSupported(const char* t) {
    if (!t) return true;
    if (*t == '.') t++;
    char buf[8] = {};
    size_t n = std::strlen(t);
    if (n == 0 or n >= sizeof(buf)) return false;
    for (size_t i = 0; i < n; i++) buf[i] = (char)std::tolower((unsigned char)t[i]);
    static const char* ok[] = { "png", "jpg", "jpeg", "bmp", "tga", "gif", "psd", "hdr", "pic", "ppm", "pgm", "pnm" };
    for (const char* e : ok) if (std::strcmp(buf, e) == 0) return true;
    return false;
}

Image LoadImageFromMemory(const char* fileType, const unsigned char* fileData, int dataSize) {
    Image img = { nullptr, 0, 0 };
    if (!fileData or dataSize <= 0) return img;
    if (!ImageTypeSupported(fileType)) {
        std::fprintf(stderr, "unsupported image type: %s\n", fileType);
        return img;
    }
    int comp = 0;
    img.data = stbi_load_from_memory(fileData, dataSize, &img.width, &img.height, &comp, 4);
    if (!img.data) {
        std::fprintf(stderr, "image decode failed: %s\n", stbi_failure_reason());
        img.width = img.height = 0;
    }
    return img;
}

Image LoadImage(const char* fileName) {
    Image img = { nullptr, 0, 0 };
    std::vector<unsigned char> bytes;
    if (!ReadAsset(fileName, bytes)) {
        std::fprintf(stderr, "asset read failed: %s\n", fileName);
        return img;
    }
    int comp = 0;
    img.data = stbi_load_from_memory(bytes.data(), (int)bytes.size(), &img.width, &img.height, &comp, 4);
    if (!img.data) {
        std::fprintf(stderr, "image decode failed: %s (%s)\n", fileName, stbi_failure_reason());
        img.width = img.height = 0;
    }
    return img;
}

void UnloadImage(Image& img) {
    if (img.data) stbi_image_free(img.data);
    img = { nullptr, 0, 0 };
}

Image ImageCopy(const Image& img) {
    Image ret = { nullptr, 0, 0 };
    if (!img.data or img.width <= 0 or img.height <= 0) return ret;
    size_t s = (size_t)img.width * img.height * 4;
    void* p = std::malloc(s);
    if (!p) return ret;
    std::memcpy(p, img.data, s);
    ret = { p, img.width, img.height };
    return ret;
}

GLenum CheckGLError(const char* where) {
	GLenum err = glGetError();
	if (err != GL_NO_ERROR) {
		GetCurrentCoreContext()->lastGLError = err;
		SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GL error 0x%x at %s", err, where ? where : "?");
		if (err == GL_OUT_OF_MEMORY) {
			#ifdef SIMPLEUI_MOBILE
				GetCurrentCoreContext()->lowMemoryWarning = true;
				GetCurrentCoreContext()->onLowMemory();
			#endif
		}
	}
	if (err == GL_CONTEXT_LOST) {
		#ifdef SIMPLEUI_MOBILE
			GetCurrentCoreContext()->needsGpuReload = true;
		#endif
	}
	return err;
}

#ifndef GLES30
	void SetTextureFilter(const Texture& t, TextureFilter f) {
		bool mip = t.mipmaps > 1;
		GLint mn = f == FILTER_POINT ? (mip ? GL_NEAREST_MIPMAP_NEAREST : GL_NEAREST) : (mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
		GLint mg = f == FILTER_POINT ? GL_NEAREST : GL_LINEAR;
		glTextureParameteri(t.id, GL_TEXTURE_MIN_FILTER, mn);
		glTextureParameteri(t.id, GL_TEXTURE_MAG_FILTER, mg);
	}

	int MipLevelCount(int w, int h) {
		int m = w > h ? w : h;
		int n = 1;
		while (m > 1) {
			m >>= 1;
			n++;
		}
		return n;
	}

	void GenTextureMipmaps(Texture& t) {
		if (!t.id) return;
		if (t.mipmaps > 1) {
			glGenerateTextureMipmap(t.id);
			return;
		}
		int levels = MipLevelCount(t.width, t.height);
		if (levels <= 1) return;

		GLint minF = 0, wrapS = 0, wrapT = 0;
		glGetTextureParameteriv(t.id, GL_TEXTURE_MIN_FILTER, &minF);
		glGetTextureParameteriv(t.id, GL_TEXTURE_WRAP_S, &wrapS);
		glGetTextureParameteriv(t.id, GL_TEXTURE_WRAP_T, &wrapT);
		bool point = minF == GL_NEAREST or minF == GL_NEAREST_MIPMAP_NEAREST or minF == GL_NEAREST_MIPMAP_LINEAR;

		GLuint id = 0;
		glCreateTextures(GL_TEXTURE_2D, 1, &id);
		glTextureStorage2D(id, levels, GL_RGBA8, t.width, t.height);
		glCopyImageSubData(t.id, GL_TEXTURE_2D, 0, 0, 0, 0, id, GL_TEXTURE_2D, 0, 0, 0, 0, t.width, t.height, 1);
		glDeleteTextures(1, &t.id);

		t.id = id;
		t.mipmaps = levels;
		glTextureParameteri(id, GL_TEXTURE_WRAP_S, wrapS);
		glTextureParameteri(id, GL_TEXTURE_WRAP_T, wrapT);
		SetTextureFilter(t, point ? FILTER_POINT : FILTER_BILINEAR);
		glGenerateTextureMipmap(id);
	}

	void GenTextureMipmaps(RenderTexture& rt) {
		GenTextureMipmaps(rt.texture);
		glNamedFramebufferTexture(rt.id, GL_COLOR_ATTACHMENT0, rt.texture.id, 0);
	}

	void SetTextureWrap(const Texture& t, TextureWrap w) {
		GLint v = w == WRAP_REPEAT ? GL_REPEAT : GL_CLAMP_TO_EDGE;
		glTextureParameteri(t.id, GL_TEXTURE_WRAP_S, v);
		glTextureParameteri(t.id, GL_TEXTURE_WRAP_T, v);
	}

	Texture LoadTextureFromImage(const Image& img) {
		Texture t = { 0, img.width, img.height };
		if (!img.data or img.width <= 0 or img.height <= 0) return t;
		glCreateTextures(GL_TEXTURE_2D, 1, &t.id);
		glTextureStorage2D(t.id, 1, GL_RGBA8, img.width, img.height);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTextureSubImage2D(t.id, 0, 0, 0, img.width, img.height, GL_RGBA, GL_UNSIGNED_BYTE, img.data);
		SetTextureFilter(t, FILTER_BILINEAR);
		SetTextureWrap(t, WRAP_CLAMP);
		return t;
	}

	void UnloadTexture(Texture& t) {
		if (t.id) glDeleteTextures(1, &t.id);
		t = {};
	}

	Image LoadImageFromTexture(const Texture& t) {
		Image img = { std::malloc((size_t)t.width * t.height * 4), t.width, t.height };
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glGetTextureImage(t.id, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLsizei)((size_t)t.width * t.height * 4), img.data);
		return img;
	}

	RenderTexture LoadRenderTexture(int w, int h) {
		RenderTexture rt = {};
		rt.texture = { 0, w, h };
		glCreateTextures(GL_TEXTURE_2D, 1, &rt.texture.id);
		glTextureStorage2D(rt.texture.id, 1, GL_RGBA8, w, h);
		SetTextureFilter(rt.texture, FILTER_BILINEAR);
		SetTextureWrap(rt.texture, WRAP_CLAMP);

		glCreateFramebuffers(1, &rt.id);
		glNamedFramebufferTexture(rt.id, GL_COLOR_ATTACHMENT0, rt.texture.id, 0);

		GLenum status = glCheckNamedFramebufferStatus(rt.id, GL_FRAMEBUFFER);
		if (status != GL_FRAMEBUFFER_COMPLETE) {
			std::fprintf(stderr, "framebuffer incomplete: 0x%x\n", status);
			glDeleteFramebuffers(1, &rt.id);
			glDeleteTextures(1, &rt.texture.id);
			return {};
		}

		GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);
		if (scissorWasEnabled) glDisable(GL_SCISSOR_TEST);
		const float zero[4] = { 0, 0, 0, 0 };
		glClearNamedFramebufferfv(rt.id, GL_COLOR, 0, zero);
		if (scissorWasEnabled) glEnable(GL_SCISSOR_TEST);
		return rt;
	}

	void UnloadRenderTexture(RenderTexture& rt) {
		if (rt.id) glDeleteFramebuffers(1, &rt.id);
		if (rt.texture.id) glDeleteTextures(1, &rt.texture.id);
		rt = {};
	}

	void ClearRegion(const RenderTexture& rt, Rectangle r) {
		glEnable(GL_SCISSOR_TEST);
		glScissor((GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height);
		const float zero[4] = { 0, 0, 0, 0 };
		glClearNamedFramebufferfv(rt.id, GL_COLOR, 0, zero);
		glDisable(GL_SCISSOR_TEST);
	}
#else
	void ApplyTextureFilter(const Texture& t, TextureFilter f) {
		bool mip = t.mipmaps > 1;
		GLint mn = f == FILTER_POINT ? (mip ? GL_NEAREST_MIPMAP_NEAREST : GL_NEAREST) : (mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
		GLint mg = f == FILTER_POINT ? GL_NEAREST : GL_LINEAR;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mn);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mg);
	}

	void ApplyTextureWrap(TextureWrap w) {
		GLint v = w == WRAP_REPEAT ? GL_REPEAT : GL_CLAMP_TO_EDGE;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, v);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, v);
	}

	void SetTextureFilter(const Texture& t, TextureFilter f) {
		if (!t.id) return;
		TextureEdit edit(t.id);
		ApplyTextureFilter(t, f);
	}

	void SetTextureWrap(const Texture& t, TextureWrap w) {
		if (!t.id) return;
		TextureEdit edit(t.id);
		ApplyTextureWrap(w);
	}

	int MipLevelCount(int w, int h) {
		int m = w > h ? w : h;
		int n = 1;
		while (m > 1) {
			m >>= 1;
			n++;
		}
		return n;
	}

	void GenTextureMipmaps(Texture& t) {
		if (!t.id) return;
		int levels = MipLevelCount(t.width, t.height);
		if (levels <= 1) return;

		TextureEdit edit(t.id);
		if (t.mipmaps <= 1) {
			GLint minF = 0;
			glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &minF);
			bool point = minF == GL_NEAREST or minF == GL_NEAREST_MIPMAP_NEAREST or minF == GL_NEAREST_MIPMAP_LINEAR;
			t.mipmaps = levels;
			ApplyTextureFilter(t, point ? FILTER_POINT : FILTER_BILINEAR);
		}
		glGenerateMipmap(GL_TEXTURE_2D);
	}

	void GenTextureMipmaps(RenderTexture& rt) {
		GenTextureMipmaps(rt.texture);
	}

	Texture LoadTextureFromImage(const Image& img) {
		Texture t = { 0, img.width, img.height };
		if (!img.data or img.width <= 0 or img.height <= 0) return t;
		glGenTextures(1, &t.id);
		TextureEdit edit(t.id);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, img.width, img.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, img.data);

		GLenum err = CheckGLError("LoadTexture");
		if (err != GL_NO_ERROR) {
			glDeleteTextures(1, &t.id);
			return {};
		}

		ApplyTextureFilter(t, FILTER_BILINEAR);
		ApplyTextureWrap(WRAP_CLAMP);
		return t;
	}

	void UnloadTexture(Texture& t) {
		if (t.id) glDeleteTextures(1, &t.id);
		t = {};
	}

	Image LoadImageFromTexture(const Texture& t) {
		Image img = { std::malloc((size_t)t.width * t.height * 4), t.width, t.height };
		GLint prevRead = 0;
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevRead);
		GLuint fbo = 0;
		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.id, 0);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, t.width, t.height, GL_RGBA, GL_UNSIGNED_BYTE, img.data);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, prevRead);
		glDeleteFramebuffers(1, &fbo);
		return img;
	}

	void CopyTextureRegion(GLuint srcId, GLuint dstId, int dstX, int dstY, int w, int h) {
		GLint prevRead = 0;
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevRead);
		GLuint fbo = 0;
		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, srcId, 0);
		{
			TextureEdit edit(dstId);
			glCopyTexSubImage2D(GL_TEXTURE_2D, 0, dstX, dstY, 0, 0, w, h);
		}
		glBindFramebuffer(GL_READ_FRAMEBUFFER, prevRead);
		glDeleteFramebuffers(1, &fbo);
	}

	void ClearColorBuffer(GLuint fbo) {
		GLint prev = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		const float zero[4] = { 0, 0, 0, 0 };
		glClearBufferfv(GL_COLOR, 0, zero);
		glBindFramebuffer(GL_FRAMEBUFFER, prev);
	}

	RenderTexture LoadRenderTexture(int w, int h) {
		RenderTexture rt = {};
		rt.texture = { 0, w, h };
		glGenTextures(1, &rt.texture.id);
		{
			TextureEdit edit(rt.texture.id);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

			GLenum err = CheckGLError("LoadRenderTexture");
			if (err != GL_NO_ERROR) {
				glDeleteTextures(1, &rt.texture.id);
				return {};
			}

			ApplyTextureFilter(rt.texture, FILTER_BILINEAR);
			ApplyTextureWrap(WRAP_CLAMP);
		}

		GLint prevFbo = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
		glGenFramebuffers(1, &rt.id);
		glBindFramebuffer(GL_FRAMEBUFFER, rt.id);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.texture.id, 0);

		GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		if (status != GL_FRAMEBUFFER_COMPLETE) {
			std::fprintf(stderr, "framebuffer incomplete: 0x%x\n", status);
			glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
			glDeleteFramebuffers(1, &rt.id);
			glDeleteTextures(1, &rt.texture.id);
			return {};
		}

		GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);
		if (scissorWasEnabled) glDisable(GL_SCISSOR_TEST);
		const float zero[4] = { 0, 0, 0, 0 };
		glClearBufferfv(GL_COLOR, 0, zero);
		if (scissorWasEnabled) glEnable(GL_SCISSOR_TEST);
		glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
		return rt;
	}

	void UnloadRenderTexture(RenderTexture& rt) {
		if (rt.id) glDeleteFramebuffers(1, &rt.id);
		if (rt.texture.id) glDeleteTextures(1, &rt.texture.id);
		rt = {};
	}

	void ClearRegion(const RenderTexture& rt, Rectangle r) {
		glEnable(GL_SCISSOR_TEST);
		glScissor((GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height);
		ClearColorBuffer(rt.id);
		glDisable(GL_SCISSOR_TEST);
	}
#endif

BlendState BlendStateFor(BlendMode m) {
	switch (m) {
	case BLEND_ALPHA:      return { GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_FUNC_ADD, GL_FUNC_ADD, true };
	case BLEND_ADDITIVE:   return { GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ONE, GL_FUNC_ADD, GL_FUNC_ADD, true };
	case BLEND_MULTIPLIED: return { GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_FUNC_ADD, GL_FUNC_ADD, true };
	case BLEND_REPLACE:    return { GL_ONE, GL_ZERO, GL_ONE, GL_ZERO, GL_FUNC_ADD, GL_FUNC_ADD, false };
	case BLEND_CUSTOM_SEPARATE: return GetCurrentCoreContext()->custom;
	}
	return GetCurrentCoreContext()->custom;
}

void ApplyBlend() {
	BlendState s = BlendStateFor(GetCurrentCoreContext()->blend);
	if (!s.enabled) {
		glDisable(GL_BLEND);
		return;
	}
	glEnable(GL_BLEND);
	glBlendFuncSeparate(s.srcRGB, s.dstRGB, s.srcA, s.dstA);
	glBlendEquationSeparate(s.eqRGB, s.eqA);
}

void SetBlendFactorsSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcA, GLenum dstA, GLenum eqRGB, GLenum eqA) {
	GetCurrentCoreContext()->custom = { srcRGB, dstRGB, srcA, dstA, eqRGB, eqA, true };
}

void BeginBlendMode(BlendMode m) {
	GetCurrentCoreContext()->flush();
	GetCurrentCoreContext()->blend = m;
	ApplyBlend();
}

void EndBlendMode() {
	GetCurrentCoreContext()->flush();
	GetCurrentCoreContext()->blend = BLEND_ALPHA;
	ApplyBlend();
}

void BeginTextureMode(const RenderTexture& rt) {
	GetCurrentCoreContext()->flush();
	glBindFramebuffer(GL_FRAMEBUFFER, rt.id);
	glViewport(0, 0, rt.texture.width, rt.texture.height);
	OrthoYUp(GetCurrentCoreContext()->mvp, (float)rt.texture.width, (float)rt.texture.height);
}

void EndTextureMode() {
	GetCurrentCoreContext()->flush();
	glBindFramebuffer(GL_FRAMEBUFFER, GetCurrentCoreContext()->ownsWindow ? 0 : GetCurrentCoreContext()->stateBackup.fbo);
	glViewport(0, 0, GetCurrentCoreContext()->fbW, GetCurrentCoreContext()->fbH);
	OrthoYDown(GetCurrentCoreContext()->mvp, (float)GetCurrentCoreContext()->winW, (float)GetCurrentCoreContext()->winH);
}

void BeginShaderMode(Shader s) {
	GetCurrentCoreContext()->flush();
	GetCurrentCoreContext()->userProgram = s.id;
}

void EndShaderMode() {
	GetCurrentCoreContext()->flush();
	GetCurrentCoreContext()->userProgram = 0;
}

GLuint CompileStage(GLenum type, const char* src) {
	GLuint sh = glCreateShader(type);
	glShaderSource(sh, 1, &src, nullptr);
	glCompileShader(sh);
	GLint ok = 0;
	glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[2048];
		glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
		std::fprintf(stderr, "shader compile error:\n%s\n", log);
		glDeleteShader(sh);
		return 0;
	}
	return sh;
}

Shader LoadShaderFromMemory(const char* vs, const char* fs) {
	GLuint v = CompileStage(GL_VERTEX_SHADER, vs);
	GLuint f = CompileStage(GL_FRAGMENT_SHADER, fs);
	if (!v or !f) {
		if (v) glDeleteShader(v);
		if (f) glDeleteShader(f);
		return { 0 };
	}
	GLuint p = glCreateProgram();
	glAttachShader(p, v);
	glAttachShader(p, f);
	glLinkProgram(p);
	glDetachShader(p, v);
	glDetachShader(p, f);
	glDeleteShader(v);
	glDeleteShader(f);
	GLint ok = 0;
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log[2048];
		glGetProgramInfoLog(p, sizeof(log), nullptr, log);
		std::fprintf(stderr, "program link error:\n%s\n", log);
		glDeleteProgram(p);
		return { 0 };
	}
	return { p };
}

void UnloadShader(Shader& s) {
	if (s.id) glDeleteProgram(s.id);
	s.id = 0;
}

int GetShaderLocation(Shader s, const char* name) {
	return glGetUniformLocation(s.id, name);
}

bool InitCore(int w, int h) {
	GetCurrentCoreContext()->winW = w;
	GetCurrentCoreContext()->winH = h;
	OrthoYDown(GetCurrentCoreContext()->mvp, (float)w, (float)h);

	#ifndef GLES30
		glCreateVertexArrays(1, &GetCurrentCoreContext()->vao);
		glCreateBuffers(1, &GetCurrentCoreContext()->vbo);
		glNamedBufferStorage(GetCurrentCoreContext()->vbo, sizeof(Vertex) * 6, nullptr, GL_DYNAMIC_STORAGE_BIT);
		glVertexArrayVertexBuffer(GetCurrentCoreContext()->vao, 0, GetCurrentCoreContext()->vbo, 0, sizeof(Vertex));
		glEnableVertexArrayAttrib(GetCurrentCoreContext()->vao, 0);
		glEnableVertexArrayAttrib(GetCurrentCoreContext()->vao, 1);
		glEnableVertexArrayAttrib(GetCurrentCoreContext()->vao, 2);
		glVertexArrayAttribFormat(GetCurrentCoreContext()->vao, 0, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, x));
		glVertexArrayAttribFormat(GetCurrentCoreContext()->vao, 1, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, u));
		glVertexArrayAttribFormat(GetCurrentCoreContext()->vao, 2, 4, GL_UNSIGNED_BYTE, GL_TRUE, offsetof(Vertex, r));
		glVertexArrayAttribBinding(GetCurrentCoreContext()->vao, 0, 0);
		glVertexArrayAttribBinding(GetCurrentCoreContext()->vao, 1, 0);
		glVertexArrayAttribBinding(GetCurrentCoreContext()->vao, 2, 0);
	#else
		glGenVertexArrays(1, &GetCurrentCoreContext()->vao);
		glGenBuffers(1, &GetCurrentCoreContext()->vbo);
		glBindVertexArray(GetCurrentCoreContext()->vao);
		glBindBuffer(GL_ARRAY_BUFFER, GetCurrentCoreContext()->vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * 6, nullptr, GL_DYNAMIC_DRAW);
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, x)));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
		glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, r)));
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	#endif

	uint8_t px[4] = { 255, 255, 255, 255 };
	Image one = { px, 1, 1 };
	GetCurrentCoreContext()->white = LoadTextureFromImage(one);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	GetCurrentCoreContext()->blend = BLEND_ALPHA;
	ApplyBlend();
	return true;
}

MouseButton MapSDLMouseButton(uint8_t btn) {
	switch (btn) {
	case SDL_BUTTON_LEFT:   return MOUSE_BUTTON_LEFT;
	case SDL_BUTTON_RIGHT:  return MOUSE_BUTTON_RIGHT;
	case SDL_BUTTON_MIDDLE: return MOUSE_BUTTON_MIDDLE;
	default:                return MOUSE_NONE;
	}
}

void CoreResize(int w, int h) {
	GetCurrentCoreContext()->winW = w;
	GetCurrentCoreContext()->winH = h;
	if (GetCurrentCoreContext()->window) {
		SDL_GetWindowSizeInPixels(GetCurrentCoreContext()->window, &GetCurrentCoreContext()->fbW, &GetCurrentCoreContext()->fbH);
	} else {
		GetCurrentCoreContext()->fbW = w;
		GetCurrentCoreContext()->fbH = h;
	}
}

int GetCodepoint(const char* text, int* codepointSize) {
	const unsigned char* s = (const unsigned char*)text;
	if (!s or !*s) {
		if (codepointSize) *codepointSize = 1;
		return 0x3f;
	}
	int size = 1;
	int cp = 0x3f;
	unsigned char c = s[0];
 
	if (c < 0x80) {
		cp = c;
	} else if (c >= 0xc2 and c <= 0xdf) {
		if ((s[1] & 0xc0) == 0x80) {
			cp = ((c & 0x1f) << 6) | (s[1] & 0x3f);
			size = 2;
		}
	} else if (c >= 0xe0 and c <= 0xef) {
		if ((s[1] & 0xc0) == 0x80 and (s[2] & 0xc0) == 0x80) {
			int v = ((c & 0x0f) << 12) | ((s[1] & 0x3f) << 6) | (s[2] & 0x3f);
			if (v >= 0x800 and (v < 0xd800 or v > 0xdfff)) {
				cp = v;
				size = 3;
			}
		}
	} else if (c >= 0xf0 and c <= 0xf4) {
		if ((s[1] & 0xc0) == 0x80 and (s[2] & 0xc0) == 0x80 and (s[3] & 0xc0) == 0x80) {
			int v = ((c & 0x07) << 18) | ((s[1] & 0x3f) << 12) | ((s[2] & 0x3f) << 6) | (s[3] & 0x3f);
			if (v >= 0x10000 and v <= 0x10ffff) {
				cp = v;
				size = 4;
			}
		}
	}
 
	if (codepointSize) *codepointSize = size;
	return cp;
}

void ResetFrameInput() {
	std::memset(GetCurrentCoreContext()->mousePressed, 0, sizeof(GetCurrentCoreContext()->mousePressed));
	std::memset(GetCurrentCoreContext()->keyRepeated, 0, sizeof(GetCurrentCoreContext()->keyRepeated));
	std::memset(GetCurrentCoreContext()->mouseReleased, 0, sizeof(GetCurrentCoreContext()->mouseReleased));
	std::memset(GetCurrentCoreContext()->keyPressed, 0, sizeof(GetCurrentCoreContext()->keyPressed));
	#ifdef SIMPLEUI_MOBILE
		GetCurrentCoreContext()->touch.pressed = false;
		GetCurrentCoreContext()->touch.released = false;
		GetCurrentCoreContext()->touch.delta = { 0, 0 };
	#endif
	GetCurrentCoreContext()->mouseWheel = {0.0f, 0.0f};
	GetCurrentCoreContext()->charQueue.clear();
}

void ProcessEvent(const SDL_Event& e) {
	switch (e.type) {
	case SDL_EVENT_QUIT:
	case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
		GetCurrentCoreContext()->shouldClose = true;
		break;
	case SDL_EVENT_WINDOW_RESIZED:
		CoreResize(e.window.data1, e.window.data2);
		break;
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		GetCurrentCoreContext()->fbW = e.window.data1;
		GetCurrentCoreContext()->fbH = e.window.data2;
		break;
	case SDL_EVENT_WINDOW_MOUSE_ENTER:
		GetCurrentCoreContext()->cursorOnWindow = true;
		break;
	case SDL_EVENT_WINDOW_MOUSE_LEAVE:
		GetCurrentCoreContext()->cursorOnWindow = false;
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		std::memset(GetCurrentCoreContext()->keyDown, 0, sizeof(GetCurrentCoreContext()->keyDown));
		std::memset(GetCurrentCoreContext()->mouseDown, 0, sizeof(GetCurrentCoreContext()->mouseDown));
		break;
	case SDL_EVENT_MOUSE_BUTTON_DOWN: {
		MouseButton b = MapSDLMouseButton(e.button.button);
		if (b != MOUSE_NONE) {
			if (!GetCurrentCoreContext()->mouseDown[b]) GetCurrentCoreContext()->mousePressed[b] = true;
			GetCurrentCoreContext()->mouseDown[b] = true;
		}
		break;
	}
	case SDL_EVENT_MOUSE_BUTTON_UP: {
		MouseButton b = MapSDLMouseButton(e.button.button);
		if (b != MOUSE_NONE) {
			GetCurrentCoreContext()->mouseDown[b] = false;
			GetCurrentCoreContext()->mouseReleased[b] = true;
		}
		break;
	}
	case SDL_EVENT_MOUSE_WHEEL:
		GetCurrentCoreContext()->mouseWheel.y += e.wheel.y;
		GetCurrentCoreContext()->mouseWheel.x += e.wheel.x;
		break;
	case SDL_EVENT_MOUSE_MOTION:
		GetCurrentCoreContext()->mousePos = { e.motion.x, e.motion.y };
		break;
	case SDL_EVENT_KEY_DOWN: {
		SDL_Scancode sc = e.key.scancode;
		if (sc > 0 and sc < SDL_SCANCODE_COUNT) {
			if (!e.key.repeat) GetCurrentCoreContext()->keyPressed[sc] = true;
			GetCurrentCoreContext()->keyRepeated[sc] = true;
			GetCurrentCoreContext()->keyDown[sc] = true;
		}
		break;
	}
	case SDL_EVENT_KEY_UP: {
		SDL_Scancode sc = e.key.scancode;
		if (sc >= 0 and sc < SDL_SCANCODE_COUNT) {
			GetCurrentCoreContext()->keyDown[sc] = false;
		}
		break;
	}
	case SDL_EVENT_TEXT_INPUT: {
		#ifdef SIMPLEUI_MOBILE
			GetCurrentCoreContext()->imeComposition.clear();
		#endif

		const char* text = e.text.text;
		while (text and *text) {
			int sz = 0;
			int cp = GetCodepoint(text, &sz);
			if (sz <= 0) break;
			GetCurrentCoreContext()->charQueue.push_back(cp);
			text += sz;
		}
		break;
	}

	// For mobile GL ES 3.0

	#ifdef SIMPLEUI_MOBILE
		case SDL_EVENT_WILL_ENTER_BACKGROUND:
			GetCurrentCoreContext()->inBackground = true;
			break;
		case SDL_EVENT_DID_ENTER_FOREGROUND:
			GetCurrentCoreContext()->inBackground = false;
			GetCurrentCoreContext()->lastFrameTimeNS = SDL_GetTicksNS();
			break;
		case SDL_EVENT_LOW_MEMORY:
			GetCurrentCoreContext()->lowMemoryWarning = true;
			GetCurrentCoreContext()->onLowMemory(); 
			break;

		case SDL_EVENT_FINGER_DOWN: {
			if (!GetCurrentCoreContext()->touch.active) {
				GetCurrentCoreContext()->touch.active = true;
				GetCurrentCoreContext()->touch.activeFinger = e.tfinger.fingerID;
				GetCurrentCoreContext()->touch.pos = { e.tfinger.x * GetCurrentCoreContext()->winW, e.tfinger.y * GetCurrentCoreContext()->winH };
				GetCurrentCoreContext()->touch.startPos = GetCurrentCoreContext()->touch.pos;
				GetCurrentCoreContext()->touch.delta = { 0, 0 };
				GetCurrentCoreContext()->touch.pressed = true;
				GetCurrentCoreContext()->touch.dragging = false;

				GetCurrentCoreContext()->mousePressed[MOUSE_BUTTON_LEFT] = true;
				GetCurrentCoreContext()->mouseDown[MOUSE_BUTTON_LEFT] = true;
			}
			break;
		}
		case SDL_EVENT_FINGER_MOTION: {
			if (GetCurrentCoreContext()->touch.active and e.tfinger.fingerID == GetCurrentCoreContext()->touch.activeFinger) {
				Vector2 next = { e.tfinger.x * GetCurrentCoreContext()->winW, e.tfinger.y * GetCurrentCoreContext()->winH };
				GetCurrentCoreContext()->touch.delta.x += next.x - GetCurrentCoreContext()->touch.pos.x;
				GetCurrentCoreContext()->touch.delta.y += next.y - GetCurrentCoreContext()->touch.pos.y;
				GetCurrentCoreContext()->touch.pos = next;

				if (!GetCurrentCoreContext()->touch.dragging) {
					float dx = next.x - GetCurrentCoreContext()->touch.startPos.x;
					float dy = next.y - GetCurrentCoreContext()->touch.startPos.y;
					if (dx * dx + dy * dy >= GetCurrentCoreContext()->touch.dragThreshold * GetCurrentCoreContext()->touch.dragThreshold) {
						GetCurrentCoreContext()->touch.dragging = true;
					}
				}
			}
			break;
		}
		case SDL_EVENT_FINGER_UP: {
			if (GetCurrentCoreContext()->touch.active and e.tfinger.fingerID == GetCurrentCoreContext()->touch.activeFinger) {
				bool wasDragging = GetCurrentCoreContext()->touch.dragging;
				GetCurrentCoreContext()->touch.pos = { e.tfinger.x * GetCurrentCoreContext()->winW, e.tfinger.y * GetCurrentCoreContext()->winH };
				GetCurrentCoreContext()->touch.active = false;
				GetCurrentCoreContext()->touch.released = true;
				GetCurrentCoreContext()->touch.dragging = false;

				GetCurrentCoreContext()->mouseDown[MOUSE_BUTTON_LEFT] = false;
				if (!wasDragging) {
					GetCurrentCoreContext()->mouseReleased[MOUSE_BUTTON_LEFT] = true;
				}
			}
			break;
		}
		case SDL_EVENT_FINGER_CANCELED: {
			if (GetCurrentCoreContext()->touch.active and e.tfinger.fingerID == GetCurrentCoreContext()->touch.activeFinger) {
				GetCurrentCoreContext()->touch.active = false;
				GetCurrentCoreContext()->touch.dragging = false;
				GetCurrentCoreContext()->mouseDown[MOUSE_BUTTON_LEFT] = false;
			}
			break;
		}

		case SDL_EVENT_TEXT_EDITING: {
			GetCurrentCoreContext()->imeComposition = e.edit.text ? e.edit.text : "";
			GetCurrentCoreContext()->imeCursor = e.edit.start;
			GetCurrentCoreContext()->imeSelectionLen = e.edit.length;
			break;	
		}
	#endif
	case SDL_EVENT_TERMINATING:
		GetCurrentCoreContext()->shouldClose = true;
		break;

	default:
		break;
	}
}

static SDL_WindowID EventWindowID(const SDL_Event& e) {
    if (e.type >= SDL_EVENT_WINDOW_FIRST and e.type <= SDL_EVENT_WINDOW_LAST) return e.window.windowID;
    switch (e.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: return e.key.windowID;
    case SDL_EVENT_TEXT_INPUT: return e.text.windowID;
    case SDL_EVENT_TEXT_EDITING: return e.edit.windowID;
    case SDL_EVENT_MOUSE_MOTION: return e.motion.windowID;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: return e.button.windowID;
    case SDL_EVENT_MOUSE_WHEEL: return e.wheel.windowID;
    default: return 0;
    }
}

static void PushEvent(Context* c, const SDL_Event& e) {
    QueuedEvent q{ e, {} };
    if (e.type == SDL_EVENT_TEXT_INPUT and e.text.text) q.text = e.text.text;
    if (e.type == SDL_EVENT_TEXT_EDITING and e.edit.text) q.text = e.edit.text;
    std::lock_guard<std::mutex> lk(c->eventMutex);
    c->pendingEvents.push_back(std::move(q));
}

void PollEvents() {
    ResetFrameInput();
    Context* self = GetCurrentCoreContext();

    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        SDL_WindowID wid = EventWindowID(e);
        std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);
        if (wid == 0) {
            for (auto& kv : _CoreContexts) if (kv.second->windowReady) PushEvent(kv.second, e);
        } else {
            auto it = _windowOwners.find(wid);
            if (it != _windowOwners.end()) PushEvent(it->second, e);
        }
    }

    std::deque<QueuedEvent> mine;
    {
        std::lock_guard<std::mutex> lk(self->eventMutex);
        mine.swap(self->pendingEvents);
    }
    for (QueuedEvent& q : mine) {
        if (q.e.type == SDL_EVENT_TEXT_INPUT) q.e.text.text = q.text.c_str();
        if (q.e.type == SDL_EVENT_TEXT_EDITING) q.e.edit.text = q.text.c_str();
        ProcessEvent(q.e);
    }
}

GLStateBackup SaveGLState() {
	GLStateBackup s{};
	glGetIntegerv(GL_CURRENT_PROGRAM, &s.program);
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &s.vao);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &s.arrayBuffer);
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &s.fbo);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &s.activeTexture);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &s.texture2D);
	glGetIntegerv(GL_VIEWPORT, s.viewport);
	glGetIntegerv(GL_SCISSOR_BOX, s.scissorBox);
	glGetIntegerv(GL_BLEND_SRC_RGB, &s.blendSrcRGB);
	glGetIntegerv(GL_BLEND_DST_RGB, &s.blendDstRGB);
	glGetIntegerv(GL_BLEND_SRC_ALPHA, &s.blendSrcAlpha);
	glGetIntegerv(GL_BLEND_DST_ALPHA, &s.blendDstAlpha);
	glGetIntegerv(GL_BLEND_EQUATION_RGB, &s.blendEqRGB);
	glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &s.blendEqAlpha);
	s.blend = glIsEnabled(GL_BLEND);
	s.depthTest = glIsEnabled(GL_DEPTH_TEST);
	s.cullFace = glIsEnabled(GL_CULL_FACE);
	s.scissorTest = glIsEnabled(GL_SCISSOR_TEST);
	return s;
}

void RestoreGLState(const GLStateBackup& s) {
	glUseProgram(s.program);
	glBindVertexArray(s.vao);
	glBindBuffer(GL_ARRAY_BUFFER, s.arrayBuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
	glActiveTexture(s.activeTexture);
	glBindTexture(GL_TEXTURE_2D, s.texture2D);
	glViewport(s.viewport[0], s.viewport[1], s.viewport[2], s.viewport[3]);
	glScissor(s.scissorBox[0], s.scissorBox[1], s.scissorBox[2], s.scissorBox[3]);
	glBlendEquationSeparate(s.blendEqRGB, s.blendEqAlpha);
	glBlendFuncSeparate(s.blendSrcRGB, s.blendDstRGB, s.blendSrcAlpha, s.blendDstAlpha);
	if (s.blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
	if (s.depthTest) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
	if (s.cullFace) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
	if (s.scissorTest) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
}

void BeginOverlay(int winW, int winH, int fbW, int fbH, float dt) {
	GetCurrentCoreContext()->stateBackup = SaveGLState();
	GetCurrentCoreContext()->winW = winW;
	GetCurrentCoreContext()->winH = winH;
	GetCurrentCoreContext()->fbW = fbW;
	GetCurrentCoreContext()->fbH = fbH;
	GetCurrentCoreContext()->frameTime = dt;

	glViewport(0, 0, fbW, fbH);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	OrthoYDown(GetCurrentCoreContext()->mvp, (float)winW, (float)winH);
}

void EndOverlay() {
	GetCurrentCoreContext()->flush();
	RestoreGLState(GetCurrentCoreContext()->stateBackup);
	ResetFrameInput();
}

void restoreGPUcontext();

void DebugKillGLContext() {
	if (!GetCurrentCoreContext()->window) return;
	SDL_GL_MakeCurrent(GetCurrentCoreContext()->window, nullptr);
	if (GetCurrentCoreContext()->glContext) {
		SDL_GL_DestroyContext(GetCurrentCoreContext()->glContext);
		GetCurrentCoreContext()->glContext = nullptr;
	}
}

void BeginDrawing() {
	#ifdef SIMPLEUI_MOBILE
		if (GetCurrentCoreContext()->inBackground) return;

		if (SDL_GL_GetCurrentContext() == nullptr) {
			GetCurrentCoreContext()->needsGpuReload = true;
			restoreGPUcontext();
			return;
		}
	#endif
	
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, GetCurrentCoreContext()->fbW, GetCurrentCoreContext()->fbH);
	OrthoYDown(GetCurrentCoreContext()->mvp, (float)GetCurrentCoreContext()->winW, (float)GetCurrentCoreContext()->winH);
}

void ClearBackground(Color c) {
	#ifdef SIMPLEUI_MOBILE
		if (GetCurrentCoreContext()->inBackground) return;
	#endif
	glClearColor(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
	glClear(GL_COLOR_BUFFER_BIT);
}

void EndDrawing() {
	#ifdef SIMPLEUI_MOBILE
		if (GetCurrentCoreContext()->inBackground) {
			GetCurrentCoreContext()->lastFrameTimeNS = SDL_GetTicksNS();
			GetCurrentCoreContext()->frameTime = 0.0f;
			PollEvents();
			return;
		}
	#endif

	if (!GetCurrentCoreContext()->window) return;

	#ifdef SIMPLEUI_MOBILE
		if (SDL_GL_GetCurrentContext() == nullptr) {
			GetCurrentCoreContext()->needsGpuReload = true;
			restoreGPUcontext();
			PollEvents();
			return;
		}
	#endif

	GetCurrentCoreContext()->flush();

	#ifdef SIMPLEUI_MOBILE
		bool lost = CheckGLError("EndDrawing") == GL_CONTEXT_LOST;
		bool swapped = SDL_GL_SwapWindow(GetCurrentCoreContext()->window);
		if (lost or !swapped) {
			GetCurrentCoreContext()->needsGpuReload = true;
			restoreGPUcontext();
			PollEvents();
			return;
		}
	#else
		SDL_GL_SwapWindow(GetCurrentCoreContext()->window);
	#endif

	uint64_t now = SDL_GetTicksNS();
	uint64_t elapsed = now - GetCurrentCoreContext()->lastFrameTimeNS;
	if (GetCurrentCoreContext()->targetFPS > 0) {
		uint64_t targetNS = 1000000000ULL / (uint64_t)GetCurrentCoreContext()->targetFPS;
		if (elapsed < targetNS) {
			SDL_DelayPrecise(targetNS - elapsed);
			now = SDL_GetTicksNS();
			elapsed = now - GetCurrentCoreContext()->lastFrameTimeNS;
		}
	}
	GetCurrentCoreContext()->frameTime = (float)elapsed / 1e9f;
	GetCurrentCoreContext()->lastFrameTimeNS = now;

	PollEvents();
}

#ifndef GLES30
	void UpdateTextureRec(const Texture& t, Rectangle r, const void* rgba) {
		if (!t.id or !rgba) return;
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTextureSubImage2D(t.id, 0, (GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
		if (t.mipmaps > 1) glGenerateTextureMipmap(t.id);
	}
#else
	void UpdateTextureRec(const Texture& t, Rectangle r, const void* rgba) {
		if (!t.id or !rgba) return;
		TextureEdit edit(t.id);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexSubImage2D(GL_TEXTURE_2D, 0, (GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
		if (t.mipmaps > 1) glGenerateMipmap(GL_TEXTURE_2D);
	}
#endif

void UpdateTexture(const Texture& t, const void* rgba) {
	UpdateTextureRec(t, { 0, 0, (float)t.width, (float)t.height }, rgba);
}
 
int* LoadCodepoints(const char* text, int* count) {
	int len = (int)std::strlen(text);
	int* out = (int*)std::malloc(sizeof(int) * (len > 0 ? len : 1));
	int n = 0;
	for (int i = 0; i < len;) {
		int sz = 1;
		out[n++] = GetCodepoint(text + i, &sz);
		i += sz;
	}
	if (n < len) {
		int* shrunk = (int*)std::realloc(out, sizeof(int) * (n > 0 ? n : 1));
		if (shrunk) out = shrunk;
	}
	if (count) *count = n;
	return out;
}
 
void UnloadCodepoints(int* codepoints) {
	std::free(codepoints);
}
 
const char* CodepointToUTF8(int codepoint, int* utf8Size) {
	static thread_local char utf8[8];
	std::memset(utf8, 0, sizeof(utf8));
	int size = 0;
 
	if (codepoint >= 0xd800 and codepoint <= 0xdfff) codepoint = 0xfffd;
 
	if (codepoint < 0) {
		utf8[0] = (char)0xef; utf8[1] = (char)0xbf; utf8[2] = (char)0xbd;
		size = 3;
	} else if (codepoint <= 0x7f) {
		utf8[0] = (char)codepoint;
		size = 1;
	} else if (codepoint <= 0x7ff) {
		utf8[0] = (char)(0xc0 | (codepoint >> 6));
		utf8[1] = (char)(0x80 | (codepoint & 0x3f));
		size = 2;
	} else if (codepoint <= 0xffff) {
		utf8[0] = (char)(0xe0 | (codepoint >> 12));
		utf8[1] = (char)(0x80 | ((codepoint >> 6) & 0x3f));
		utf8[2] = (char)(0x80 | (codepoint & 0x3f));
		size = 3;
	} else if (codepoint <= 0x10ffff) {
		utf8[0] = (char)(0xf0 | (codepoint >> 18));
		utf8[1] = (char)(0x80 | ((codepoint >> 12) & 0x3f));
		utf8[2] = (char)(0x80 | ((codepoint >> 6) & 0x3f));
		utf8[3] = (char)(0x80 | (codepoint & 0x3f));
		size = 4;
	} else {
		utf8[0] = (char)0xef; utf8[1] = (char)0xbf; utf8[2] = (char)0xbd;
		size = 3;
	}
 
	if (utf8Size) *utf8Size = size;
	return utf8;
}

Color ColorLerp(Color a, Color b, float t) {
    Color color{};

    t = std::clamp(t, 0.0f, 1.0f);

    color.r = (uint8_t)((1.0f - t)*a.r + t*b.r);
    color.g = (uint8_t)((1.0f - t)*a.g + t*b.g);
    color.b = (uint8_t)((1.0f - t)*a.b + t*b.b);
    color.a = (uint8_t)((1.0f - t)*a.a + t*b.a);

    return color;
}

Color ColorFromHSV(float hue, float saturation, float value) {
    float h = std::fmod(hue, 360.0f);
    if (h < 0.0f) h += 360.0f;

    float c = value * saturation;
    float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = value - c;

    float r = 0.0f, g = 0.0f, b = 0.0f;

    if (h < 60.0f) {
        r = c; g = x; b = 0.0f;
    } else if (h < 120.0f) {
        r = x; g = c; b = 0.0f;
    } else if (h < 180.0f) {
        r = 0.0f; g = c; b = x;
    } else if (h < 240.0f) {
        r = 0.0f; g = x; b = c;
    } else if (h < 300.0f) {
        r = x; g = 0.0f; b = c;
    } else {
        r = c; g = 0.0f; b = x;
    }

    return {
        static_cast<uint8_t>(std::round((r + m) * 255.0f)),
        static_cast<uint8_t>(std::round((g + m) * 255.0f)),
        static_cast<uint8_t>(std::round((b + m) * 255.0f)),
        255
    };
}

bool IsMouseButtonPressed(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return GetCurrentCoreContext()->mousePressed[t];
}

bool IsMouseButtonDown(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return GetCurrentCoreContext()->mouseDown[t];
}

bool IsMouseButtonUp(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return !GetCurrentCoreContext()->mouseDown[t];
}

bool IsMouseButtonReleased(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return GetCurrentCoreContext()->mouseReleased[t];
}

bool IsKeyPressed(int key) {
	if (key < 0 or key >= SDL_SCANCODE_COUNT) return false;
	return GetCurrentCoreContext()->keyPressed[key];
}

bool IsKeyDown(int key) {
	if (key < 0 or key >= SDL_SCANCODE_COUNT) return false;
	return GetCurrentCoreContext()->keyDown[key];
}

bool IsKeyRepeated(int key) {
    if (key < 0 or key >= SDL_SCANCODE_COUNT) return false;
    return GetCurrentCoreContext()->keyRepeated[key];
}

int GetCharPressed() {
	if (GetCurrentCoreContext()->charQueue.empty()) return 0;
	int cp = GetCurrentCoreContext()->charQueue.front();
	GetCurrentCoreContext()->charQueue.pop_front();
	return cp;
}

bool IsDragging() {
#ifdef SIMPLEUI_MOBILE
	return GetCurrentCoreContext()->touch.dragging;
#else
	return false;
#endif
}

float GetMouseWheelMoveY() {
#ifdef SIMPLEUI_MOBILE
	if (GetCurrentCoreContext()->touch.dragging) return GetCurrentCoreContext()->touch.delta.y * 0.05f;
#endif
	return GetCurrentCoreContext()->mouseWheel.y;
}

float GetMouseWheelMoveX() {
#ifdef SIMPLEUI_MOBILE
	if (GetCurrentCoreContext()->touch.dragging) return GetCurrentCoreContext()->touch.delta.x * 0.05f;
#endif
	return GetCurrentCoreContext()->mouseWheel.x;
}

bool IsWindowReady() {
	return GetCurrentCoreContext()->windowReady;
}

bool IsWindowMaximized() {
	return GetCurrentCoreContext()->window and (SDL_GetWindowFlags(GetCurrentCoreContext()->window) & SDL_WINDOW_MAXIMIZED) != 0;
}

void MaximizeWindow() {
	if (GetCurrentCoreContext()->window) SDL_MaximizeWindow(GetCurrentCoreContext()->window);
}

void MinimizeWindow() {
	if (GetCurrentCoreContext()->window) SDL_MinimizeWindow(GetCurrentCoreContext()->window);
}

void RestoreWindow() {
	if (GetCurrentCoreContext()->window) SDL_RestoreWindow(GetCurrentCoreContext()->window);
}

bool IsWindowFullscreen() {
	return GetCurrentCoreContext()->window and (SDL_GetWindowFlags(GetCurrentCoreContext()->window) & SDL_WINDOW_FULLSCREEN) != 0;
}

void ToggleFullscreen() {
	if (GetCurrentCoreContext()->window) SDL_SetWindowFullscreen(GetCurrentCoreContext()->window, !IsWindowFullscreen());
}

void SetMouseCursor(int cursor) {
	if (cursor == GetCurrentCoreContext()->currentCursorId) return;
	SDL_Cursor* next = SDL_CreateSystemCursor(static_cast<SDL_SystemCursor>(cursor));
	if (!next) return;
	SDL_SetCursor(next);
	if (GetCurrentCoreContext()->activeCursor) SDL_DestroyCursor(GetCurrentCoreContext()->activeCursor);
	GetCurrentCoreContext()->activeCursor = next;
	GetCurrentCoreContext()->currentCursorId = cursor;
}

bool IsCursorOnWindow() {
	return GetCurrentCoreContext()->window and GetCurrentCoreContext()->cursorOnWindow;
}

Vector2 GetMousePosition() {
	#ifdef SIMPLEUI_MOBILE
		return GetCurrentCoreContext()->touch.pos;
	#else
		float x = 0.0f, y = 0.0f;
		SDL_GetMouseState(&x, &y);
		return { x, y };
	#endif
}

int GetWindowWidth() {
	int w = 0, h = 0;
	if (GetCurrentCoreContext()->window) SDL_GetWindowSize(GetCurrentCoreContext()->window, &w, &h);
	else { w = GetCurrentCoreContext()->winW; h = GetCurrentCoreContext()->winH; }
	return w;
}

int GetWindowHeight() {
	int w = 0, h = 0;
	if (GetCurrentCoreContext()->window) SDL_GetWindowSize(GetCurrentCoreContext()->window, &w, &h);
    else { w = GetCurrentCoreContext()->winW; h = GetCurrentCoreContext()->winH; }
	return h;
}

void SetWindowPosition(int x, int y) {
	if (GetCurrentCoreContext()->window) SDL_SetWindowPosition(GetCurrentCoreContext()->window, x, y);
}

Vector2 GetWindowPosition() {
	int x = 0, y = 0;
	if (GetCurrentCoreContext()->window) SDL_GetWindowPosition(GetCurrentCoreContext()->window, &x, &y);
	return { (float)x, (float)y };
}

void SetWindowSize(int width, int height) {
#ifndef SIMPLEUI_MOBILE
    if (!GetCurrentCoreContext()->window) return;
	SDL_SetWindowSize(GetCurrentCoreContext()->window, width, height);
	CoreResize(width, height);
#endif
}

void SetWindowMinSize(int width, int height) {
#ifndef SIMPLEUI_MOBILE
    if (GetCurrentCoreContext()->window) SDL_SetWindowMinimumSize(GetCurrentCoreContext()->window, width, height);
#endif
}

void SetWindowIcon(const Image& icon) {
#ifndef SIMPLEUI_MOBILE
    if (!GetCurrentCoreContext()->window or !icon.data or icon.width <= 0 or icon.height <= 0) return;
	SDL_Surface* surf = SDL_CreateSurfaceFrom(
		icon.width,
		icon.height,
		SDL_PIXELFORMAT_RGBA32,
		icon.data,
		icon.width * 4
	);
	if (!surf) return;
	SDL_SetWindowIcon(GetCurrentCoreContext()->window, surf);
	SDL_DestroySurface(surf);
#endif
}

void SetConfigFlags(unsigned int flags) {
	GetCurrentCoreContext()->configFlags = flags;
}

void DestroyGLResources() {
	#ifndef SIMPLEUI_TEST
	return;
	#endif

	SIMPLEUI_CORE::UnloadTexture(GetCurrentCoreContext()->white);
	if (GetCurrentCoreContext()->vao) {
		glDeleteVertexArrays(1, &GetCurrentCoreContext()->vao);
		GetCurrentCoreContext()->vao = 0;
	}
	if (GetCurrentCoreContext()->vbo) {
		glDeleteBuffers(1, &GetCurrentCoreContext()->vbo);
		GetCurrentCoreContext()->vbo = 0;
	}
}

void CloseWindow() {
	if (GetCurrentCoreContext()->activeCursor) {
		SDL_DestroyCursor(GetCurrentCoreContext()->activeCursor);
		GetCurrentCoreContext()->activeCursor = nullptr;
		GetCurrentCoreContext()->currentCursorId = -1;
	}

	DestroyGLResources();

	if (GetCurrentCoreContext()->ownsWindow) {
		if (GetCurrentCoreContext()->glContext) {
			SDL_GL_DestroyContext(GetCurrentCoreContext()->glContext);
			GetCurrentCoreContext()->glContext = nullptr;
		}
		if (GetCurrentCoreContext()->window) {
			SDL_StopTextInput(GetCurrentCoreContext()->window);
			{
				std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);
				_windowOwners.erase(SDL_GetWindowID(GetCurrentCoreContext()->window));
			}
			SDL_DestroyWindow(GetCurrentCoreContext()->window);
			GetCurrentCoreContext()->window = nullptr;
		}
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
	} else {
		GetCurrentCoreContext()->window = nullptr;
		GetCurrentCoreContext()->glContext = nullptr;
	}

	GetCurrentCoreContext()->windowReady = false;
	GetCurrentCoreContext()->shouldClose = false;
}

void StartTextInput(Rectangle inputArea) {
	if (!GetCurrentCoreContext()->window) return;
	if (inputArea.width > 0 and inputArea.height > 0) {
		SDL_Rect r = { (int)inputArea.x, (int)inputArea.y, (int)inputArea.width, (int)inputArea.height };
		SDL_SetTextInputArea(GetCurrentCoreContext()->window, &r, 0);
	}
	SDL_StartTextInput(GetCurrentCoreContext()->window);
}

void StopTextInput() {
	if (!GetCurrentCoreContext()->window) return;
	SDL_StopTextInput(GetCurrentCoreContext()->window);
}

bool IsScreenKeyboardShown() {
	return GetCurrentCoreContext()->window and SDL_ScreenKeyboardShown(GetCurrentCoreContext()->window);
}

static std::mutex _windowInitMutex;

void InitWindow(int width, int height, const std::string& name) {
	std::lock_guard<std::mutex> lk(_windowInitMutex);

    GetCurrentCoreContext()->ownsWindow = true;

	#ifdef SIMPLEUI_MOBILE
		SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
		SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
	#endif

	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return;
	}

	#ifdef GLES30
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	#else
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	#endif
	
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	if (GetCurrentCoreContext()->configFlags & FLAG_MSAA_4X_HINT) {
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
	}

	SDL_WindowFlags winFlags = SDL_WINDOW_OPENGL;
	if (GetCurrentCoreContext()->configFlags & FLAG_FULLSCREEN_MODE)    winFlags |= SDL_WINDOW_FULLSCREEN;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_RESIZABLE)   winFlags |= SDL_WINDOW_RESIZABLE;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_UNDECORATED) winFlags |= SDL_WINDOW_BORDERLESS;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_HIDDEN)      winFlags |= SDL_WINDOW_HIDDEN;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_MINIMIZED)   winFlags |= SDL_WINDOW_MINIMIZED;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_MAXIMIZED)   winFlags |= SDL_WINDOW_MAXIMIZED;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_TOPMOST)     winFlags |= SDL_WINDOW_ALWAYS_ON_TOP;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_TRANSPARENT) winFlags |= SDL_WINDOW_TRANSPARENT;
	if (GetCurrentCoreContext()->configFlags & FLAG_WINDOW_HIGHDPI)     winFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    #ifdef SIMPLEUI_MOBILE
        SDL_DisplayID display = SDL_GetPrimaryDisplay();
        const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
        if (mode) {
            width = mode->w;
            height = mode->h;
        }
        winFlags |= SDL_WINDOW_RESIZABLE;
    #endif

    GetCurrentCoreContext()->window = SDL_CreateWindow(name.c_str(), width, height, winFlags);

	if (!GetCurrentCoreContext()->window) {
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
		return;
	}

	{
		std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);
		_windowOwners[SDL_GetWindowID(GetCurrentCoreContext()->window)] = GetCurrentCoreContext();
	}
	
	int actualW = 0, actualH = 0;

    SDL_GetWindowSize(GetCurrentCoreContext()->window, &actualW, &actualH);
    if (actualW > 0 and actualH > 0) {
        GetCurrentCoreContext()->winW = actualW;
        GetCurrentCoreContext()->winH = actualH;
    }

	GetCurrentCoreContext()->glContext = SDL_GL_CreateContext(GetCurrentCoreContext()->window);
	if (!GetCurrentCoreContext()->glContext) {
		std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
		{
			std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);
			_windowOwners.erase(SDL_GetWindowID(GetCurrentCoreContext()->window));
		}
		SDL_DestroyWindow(GetCurrentCoreContext()->window);
		GetCurrentCoreContext()->window = nullptr;
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
		return;
	}

	SDL_GL_MakeCurrent(GetCurrentCoreContext()->window, GetCurrentCoreContext()->glContext);
	SDL_GL_SetSwapInterval((GetCurrentCoreContext()->configFlags & FLAG_VSYNC_HINT) ? 1 : 0);

	if (!SUI_GLAD_LOAD((GLADloadfunc)SDL_GL_GetProcAddress)) {
		std::fprintf(stderr, "gladLoadGL failed\n");
		CloseWindow();
		return;
	}

	std::cout << glGetString(GL_VERSION) << std::endl;

	#ifndef GLES30
		if (GetCurrentCoreContext()->configFlags & FLAG_MSAA_4X_HINT) {
			glEnable(GL_MULTISAMPLE);
		}
	#endif

	if (!InitCore(width, height)) {
		CloseWindow();
		return;
	}
	CoreResize(width, height);

	SDL_StartTextInput(GetCurrentCoreContext()->window);
	GetCurrentCoreContext()->cursorOnWindow = (SDL_GetWindowFlags(GetCurrentCoreContext()->window) & SDL_WINDOW_MOUSE_FOCUS) != 0;
	GetCurrentCoreContext()->lastFrameTimeNS = SDL_GetTicksNS();
	GetCurrentCoreContext()->frameTime = 0.0f;
	GetCurrentCoreContext()->shouldClose = false;
	GetCurrentCoreContext()->windowReady = true;
}

void restoreGPUcontext() {
	GetCurrentCoreContext()->white = {};
	GetCurrentCoreContext()->vao = 0;
	GetCurrentCoreContext()->vbo = 0;
	GetCurrentCoreContext()->userProgram = 0;
	GetCurrentCoreContext()->lastGLError = GL_NO_ERROR;

	if (!GetCurrentCoreContext()->window) return;

	std::fprintf(stdout, "restoreGPUcontext: context restore started\n");

	if (GetCurrentCoreContext()->ownsWindow) {
		if (GetCurrentCoreContext()->glContext) {
			SDL_GL_DestroyContext(GetCurrentCoreContext()->glContext);
			GetCurrentCoreContext()->glContext = nullptr;
		}

		GetCurrentCoreContext()->glContext = SDL_GL_CreateContext(GetCurrentCoreContext()->window);
		if (!GetCurrentCoreContext()->glContext) {
			std::fprintf(stderr, "restoreGPUcontext: SDL_GL_CreateContext failed: %s\n", SDL_GetError());
			return;
		}
		if (!SDL_GL_MakeCurrent(GetCurrentCoreContext()->window, GetCurrentCoreContext()->glContext)) {
			std::fprintf(stderr, "restoreGPUcontext: SDL_GL_MakeCurrent failed: %s\n", SDL_GetError());
			return;
		}
		SDL_GL_SetSwapInterval((GetCurrentCoreContext()->configFlags & FLAG_VSYNC_HINT) ? 1 : 0);
	} else {
		GetCurrentCoreContext()->glContext = SDL_GL_GetCurrentContext();
		if (!GetCurrentCoreContext()->glContext) return;
	}

	if (!SUI_GLAD_LOAD((GLADloadfunc)SDL_GL_GetProcAddress)) {
		std::fprintf(stderr, "restoreGPUcontext: glad reload failed\n");
		return;
	}

	int w = 0, h = 0;
	SDL_GetWindowSize(GetCurrentCoreContext()->window, &w, &h);
	if (w <= 0 or h <= 0) {
		w = GetCurrentCoreContext()->winW;
		h = GetCurrentCoreContext()->winH;
	}

	if (!InitCore(w, h)) return;
	CoreResize(w, h);

	GetCurrentCoreContext()->lastFrameTimeNS = SDL_GetTicksNS();
	GetCurrentCoreContext()->frameTime = 0.0f;
}

bool WindowShouldClose() {
	return GetCurrentCoreContext()->shouldClose or !GetCurrentCoreContext()->window;
}

float GetFrameTime() {
	return GetCurrentCoreContext()->frameTime;
}

void SetTargetFPS(int q) {
	GetCurrentCoreContext()->targetFPS = q > 0 ? q : 0;
}

int GetCurrentMonitor() {
	if (GetCurrentCoreContext()->window) return (int)SDL_GetDisplayForWindow(GetCurrentCoreContext()->window);
	return (int)SDL_GetPrimaryDisplay();
}

int GetMonitorRefreshRate(int monitor) {
	SDL_DisplayID id = monitor > 0 ? (SDL_DisplayID)monitor : SDL_GetPrimaryDisplay();
	const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(id);
	return mode ? (int)std::lround(mode->refresh_rate) : 0;
}

const char* GetClipboardText() {
	char* raw = SDL_GetClipboardText();
	if (!raw) {
		GetCurrentCoreContext()->clipboard.clear();
		return "";
	}
	GetCurrentCoreContext()->clipboard = raw;
	SDL_free(raw);
	return GetCurrentCoreContext()->clipboard.c_str();
}

bool IsWindowVisible() {
	if (GetCurrentCoreContext() and GetCurrentCoreContext()->window) {
		SDL_WindowFlags f;
		f = SDL_GetWindowFlags(GetCurrentCoreContext()->window);

		if (f & SDL_WINDOW_MINIMIZED) return false;
		if (f & SDL_WINDOW_HIDDEN) return false;
		if (f & SDL_WINDOW_OCCLUDED) return false;
	}

	return true;
}

bool IsWindowFocused() {
	if (GetCurrentCoreContext() and GetCurrentCoreContext()->window) {
		SDL_WindowFlags f;
		f = SDL_GetWindowFlags(GetCurrentCoreContext()->window);

		return f & SDL_WINDOW_INPUT_FOCUS;
	}

	return false;
}

bool WaitForEvent(int milliseconds) {
	if (milliseconds <= 0) milliseconds = INT_MAX;

	SDL_Event e;
	bool got = SDL_WaitEventTimeout(&e, milliseconds);
	if (got) {
		SDL_WindowID wid = EventWindowID(e);
        std::lock_guard<std::mutex> lk(_contextCoreManagementMutex);
        if (wid == 0) {
            for (auto& kv : _CoreContexts) if (kv.second->windowReady) PushEvent(kv.second, e);
        } else {
            auto it = _windowOwners.find(wid);
            if (it != _windowOwners.end()) PushEvent(it->second, e);
        }
	}

	return got;
}

}