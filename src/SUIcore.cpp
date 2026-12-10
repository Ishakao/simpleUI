#include <SUIcore.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace SIMPLEUI_CORE {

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
		g.lastGLError = err;
		SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GL error 0x%x at %s", err, where ? where : "?");
		if (err == GL_OUT_OF_MEMORY) {
			#ifdef SIMPLEUI_MOBILE
				g.lowMemoryWarning = true;
				g.onLowMemory();
			#endif
		}
	}
	if (err == GL_CONTEXT_LOST) {
		#ifdef SIMPLEUI_MOBILE
			g.needsGpuReload = true;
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
	case BLEND_CUSTOM_SEPARATE: return g.custom;
	}
	return g.custom;
}

void ApplyBlend() {
	BlendState s = BlendStateFor(g.blend);
	if (!s.enabled) {
		glDisable(GL_BLEND);
		return;
	}
	glEnable(GL_BLEND);
	glBlendFuncSeparate(s.srcRGB, s.dstRGB, s.srcA, s.dstA);
	glBlendEquationSeparate(s.eqRGB, s.eqA);
}

void SetBlendFactorsSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcA, GLenum dstA, GLenum eqRGB, GLenum eqA) {
	g.custom = { srcRGB, dstRGB, srcA, dstA, eqRGB, eqA, true };
}

void BeginBlendMode(BlendMode m) {
	g.flush();
	g.blend = m;
	ApplyBlend();
}

void EndBlendMode() {
	g.flush();
	g.blend = BLEND_ALPHA;
	ApplyBlend();
}

void BeginTextureMode(const RenderTexture& rt) {
	g.flush();
	glBindFramebuffer(GL_FRAMEBUFFER, rt.id);
	glViewport(0, 0, rt.texture.width, rt.texture.height);
	OrthoYUp(g.mvp, (float)rt.texture.width, (float)rt.texture.height);
}

void EndTextureMode() {
	g.flush();
	glBindFramebuffer(GL_FRAMEBUFFER, g.ownsWindow ? 0 : g.stateBackup.fbo);
	glViewport(0, 0, g.fbW, g.fbH);
	OrthoYDown(g.mvp, (float)g.winW, (float)g.winH);
}

void BeginShaderMode(Shader s) {
	g.flush();
	g.userProgram = s.id;
}

void EndShaderMode() {
	g.flush();
	g.userProgram = 0;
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
	g.winW = w;
	g.winH = h;
	OrthoYDown(g.mvp, (float)w, (float)h);

	#ifndef GLES30
		glCreateVertexArrays(1, &g.vao);
		glCreateBuffers(1, &g.vbo);
		glNamedBufferStorage(g.vbo, sizeof(Vertex) * 6, nullptr, GL_DYNAMIC_STORAGE_BIT);
		glVertexArrayVertexBuffer(g.vao, 0, g.vbo, 0, sizeof(Vertex));
		glEnableVertexArrayAttrib(g.vao, 0);
		glEnableVertexArrayAttrib(g.vao, 1);
		glEnableVertexArrayAttrib(g.vao, 2);
		glVertexArrayAttribFormat(g.vao, 0, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, x));
		glVertexArrayAttribFormat(g.vao, 1, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, u));
		glVertexArrayAttribFormat(g.vao, 2, 4, GL_UNSIGNED_BYTE, GL_TRUE, offsetof(Vertex, r));
		glVertexArrayAttribBinding(g.vao, 0, 0);
		glVertexArrayAttribBinding(g.vao, 1, 0);
		glVertexArrayAttribBinding(g.vao, 2, 0);
	#else
		glGenVertexArrays(1, &g.vao);
		glGenBuffers(1, &g.vbo);
		glBindVertexArray(g.vao);
		glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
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
	g.white = LoadTextureFromImage(one);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	g.blend = BLEND_ALPHA;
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
	g.winW = w;
	g.winH = h;
	if (g.window) {
		SDL_GetWindowSizeInPixels(g.window, &g.fbW, &g.fbH);
	} else {
		g.fbW = w;
		g.fbH = h;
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
	std::memset(g.mousePressed, 0, sizeof(g.mousePressed));
	std::memset(g.keyRepeated, 0, sizeof(g.keyRepeated));
	std::memset(g.mouseReleased, 0, sizeof(g.mouseReleased));
	std::memset(g.keyPressed, 0, sizeof(g.keyPressed));
	#ifdef SIMPLEUI_MOBILE
		g.touch.pressed = false;
		g.touch.released = false;
		g.touch.delta = { 0, 0 };
	#endif
	g.mouseWheel = {0.0f, 0.0f};
	g.charQueue.clear();
}

void ProcessEvent(const SDL_Event& e) {
	switch (e.type) {
	case SDL_EVENT_QUIT:
	case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
		g.shouldClose = true;
		break;
	case SDL_EVENT_WINDOW_RESIZED:
		CoreResize(e.window.data1, e.window.data2);
		break;
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		g.fbW = e.window.data1;
		g.fbH = e.window.data2;
		break;
	case SDL_EVENT_WINDOW_MOUSE_ENTER:
		g.cursorOnWindow = true;
		break;
	case SDL_EVENT_WINDOW_MOUSE_LEAVE:
		g.cursorOnWindow = false;
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		std::memset(g.keyDown, 0, sizeof(g.keyDown));
		std::memset(g.mouseDown, 0, sizeof(g.mouseDown));
		break;
	case SDL_EVENT_MOUSE_BUTTON_DOWN: {
		MouseButton b = MapSDLMouseButton(e.button.button);
		if (b != MOUSE_NONE) {
			if (!g.mouseDown[b]) g.mousePressed[b] = true;
			g.mouseDown[b] = true;
		}
		break;
	}
	case SDL_EVENT_MOUSE_BUTTON_UP: {
		MouseButton b = MapSDLMouseButton(e.button.button);
		if (b != MOUSE_NONE) {
			g.mouseDown[b] = false;
			g.mouseReleased[b] = true;
		}
		break;
	}
	case SDL_EVENT_MOUSE_WHEEL:
		g.mouseWheel.y += e.wheel.y;
		g.mouseWheel.x += e.wheel.x;
		break;
	case SDL_EVENT_KEY_DOWN: {
		SDL_Scancode sc = e.key.scancode;
		if (sc > 0 and sc < SDL_SCANCODE_COUNT) {
			if (!e.key.repeat) g.keyPressed[sc] = true;
			g.keyRepeated[sc] = true;
			g.keyDown[sc] = true;
		}
		break;
	}
	case SDL_EVENT_KEY_UP: {
		SDL_Scancode sc = e.key.scancode;
		if (sc >= 0 and sc < SDL_SCANCODE_COUNT) {
			g.keyDown[sc] = false;
		}
		break;
	}
	case SDL_EVENT_TEXT_INPUT: {
		#ifdef SIMPLEUI_MOBILE
			g.imeComposition.clear();
		#endif

		const char* text = e.text.text;
		while (text and *text) {
			int sz = 0;
			int cp = GetCodepoint(text, &sz);
			if (sz <= 0) break;
			g.charQueue.push_back(cp);
			text += sz;
		}
		break;
	}

	// For mobile GL ES 3.0

	#ifdef SIMPLEUI_MOBILE
		case SDL_EVENT_WILL_ENTER_BACKGROUND:
			g.inBackground = true;
			break;
		case SDL_EVENT_DID_ENTER_FOREGROUND:
			g.inBackground = false;
			g.lastFrameTimeNS = SDL_GetTicksNS();
			break;
		case SDL_EVENT_LOW_MEMORY:
			g.lowMemoryWarning = true;
			g.onLowMemory(); 
			break;

		case SDL_EVENT_FINGER_DOWN: {
			if (!g.touch.active) {
				g.touch.active = true;
				g.touch.activeFinger = e.tfinger.fingerID;
				g.touch.pos = { e.tfinger.x * g.winW, e.tfinger.y * g.winH };
				g.touch.startPos = g.touch.pos;
				g.touch.delta = { 0, 0 };
				g.touch.pressed = true;
				g.touch.dragging = false;

				g.mousePressed[MOUSE_BUTTON_LEFT] = true;
				g.mouseDown[MOUSE_BUTTON_LEFT] = true;
			}
			break;
		}
		case SDL_EVENT_FINGER_MOTION: {
			if (g.touch.active and e.tfinger.fingerID == g.touch.activeFinger) {
				Vector2 next = { e.tfinger.x * g.winW, e.tfinger.y * g.winH };
				g.touch.delta.x += next.x - g.touch.pos.x;
				g.touch.delta.y += next.y - g.touch.pos.y;
				g.touch.pos = next;

				if (!g.touch.dragging) {
					float dx = next.x - g.touch.startPos.x;
					float dy = next.y - g.touch.startPos.y;
					if (dx * dx + dy * dy >= g.touch.dragThreshold * g.touch.dragThreshold) {
						g.touch.dragging = true;
					}
				}
			}
			break;
		}
		case SDL_EVENT_FINGER_UP: {
			if (g.touch.active and e.tfinger.fingerID == g.touch.activeFinger) {
				bool wasDragging = g.touch.dragging;
				g.touch.pos = { e.tfinger.x * g.winW, e.tfinger.y * g.winH };
				g.touch.active = false;
				g.touch.released = true;
				g.touch.dragging = false;

				g.mouseDown[MOUSE_BUTTON_LEFT] = false;
				if (!wasDragging) {
					g.mouseReleased[MOUSE_BUTTON_LEFT] = true;
				}
			}
			break;
		}
		case SDL_EVENT_FINGER_CANCELED: {
			if (g.touch.active and e.tfinger.fingerID == g.touch.activeFinger) {
				g.touch.active = false;
				g.touch.dragging = false;
				g.mouseDown[MOUSE_BUTTON_LEFT] = false;
			}
			break;
		}

		case SDL_EVENT_TEXT_EDITING: {
			g.imeComposition = e.edit.text ? e.edit.text : "";
			g.imeCursor = e.edit.start;
			g.imeSelectionLen = e.edit.length;
			break;	
		}
	#endif
	case SDL_EVENT_TERMINATING:
		g.shouldClose = true;
		break;

	default:
		break;
	}
}

void PollEvents() {
	ResetFrameInput();
	SDL_Event e;
	while (SDL_PollEvent(&e)) {
		ProcessEvent(e);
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
	g.stateBackup = SaveGLState();
	g.winW = winW;
	g.winH = winH;
	g.fbW = fbW;
	g.fbH = fbH;
	g.frameTime = dt;

	glViewport(0, 0, fbW, fbH);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	OrthoYDown(g.mvp, (float)winW, (float)winH);
}

void EndOverlay() {
	g.flush();
	RestoreGLState(g.stateBackup);
	ResetFrameInput();
}

void restoreGPUcontext();

void DebugKillGLContext() {
	if (!g.window) return;
	SDL_GL_MakeCurrent(g.window, nullptr);
	if (g.glContext) {
		SDL_GL_DestroyContext(g.glContext);
		g.glContext = nullptr;
	}
}

void BeginDrawing() {
	#ifdef SIMPLEUI_MOBILE
		if (g.inBackground) return;

		if (SDL_GL_GetCurrentContext() == nullptr) {
			g.needsGpuReload = true;
			restoreGPUcontext();
			return;
		}
	#endif
	
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, g.fbW, g.fbH);
	OrthoYDown(g.mvp, (float)g.winW, (float)g.winH);
}

void ClearBackground(Color c) {
	#ifdef SIMPLEUI_MOBILE
		if (g.inBackground) return;
	#endif
	glClearColor(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
	glClear(GL_COLOR_BUFFER_BIT);
}

void EndDrawing() {
	#ifdef SIMPLEUI_MOBILE
		if (g.inBackground) {
			SDL_Delay(16);
			g.lastFrameTimeNS = SDL_GetTicksNS();
			g.frameTime = 0.0f;
			PollEvents();
			return;
		}
	#endif

	if (!g.window) return;

	#ifdef SIMPLEUI_MOBILE
		if (SDL_GL_GetCurrentContext() == nullptr) {
			g.needsGpuReload = true;
			restoreGPUcontext();
			PollEvents();
			return;
		}
	#endif

	g.flush();

	#ifdef SIMPLEUI_MOBILE
		bool lost = CheckGLError("EndDrawing") == GL_CONTEXT_LOST;
		bool swapped = SDL_GL_SwapWindow(g.window);
		if (lost or !swapped) {
			g.needsGpuReload = true;
			restoreGPUcontext();
			PollEvents();
			return;
		}
	#else
		SDL_GL_SwapWindow(g.window);
	#endif

	uint64_t now = SDL_GetTicksNS();
	uint64_t elapsed = now - g.lastFrameTimeNS;
	if (g.targetFPS > 0) {
		uint64_t targetNS = 1000000000ULL / (uint64_t)g.targetFPS;
		if (elapsed < targetNS) {
			SDL_DelayPrecise(targetNS - elapsed);
			now = SDL_GetTicksNS();
			elapsed = now - g.lastFrameTimeNS;
		}
	}
	g.frameTime = (float)elapsed / 1e9f;
	g.lastFrameTimeNS = now;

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
	return g.mousePressed[t];
}

bool IsMouseButtonDown(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return g.mouseDown[t];
}

bool IsMouseButtonUp(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return !g.mouseDown[t];
}

bool IsMouseButtonReleased(MouseButton t) {
	if (t < 0 or t >= MOUSE_BUTTON_COUNT) return false;
	return g.mouseReleased[t];
}

bool IsKeyPressed(int key) {
	if (key < 0 or key >= SDL_SCANCODE_COUNT) return false;
	return g.keyPressed[key];
}

bool IsKeyDown(int key) {
	if (key < 0 or key >= SDL_SCANCODE_COUNT) return false;
	return g.keyDown[key];
}

bool IsKeyRepeated(int key) {
    if (key < 0 or key >= SDL_SCANCODE_COUNT) return false;
    return g.keyRepeated[key];
}

int GetCharPressed() {
	if (g.charQueue.empty()) return 0;
	int cp = g.charQueue.front();
	g.charQueue.pop_front();
	return cp;
}

bool IsDragging() {
#ifdef SIMPLEUI_MOBILE
	return g.touch.dragging;
#else
	return false;
#endif
}

float GetMouseWheelMoveY() {
#ifdef SIMPLEUI_MOBILE
	if (g.touch.dragging) return g.touch.delta.y * 0.05f;
#endif
	return g.mouseWheel.y;
}

float GetMouseWheelMoveX() {
#ifdef SIMPLEUI_MOBILE
	if (g.touch.dragging) return g.touch.delta.x * 0.05f;
#endif
	return g.mouseWheel.x;
}

bool IsWindowReady() {
	return g.windowReady;
}

bool IsWindowMaximized() {
	return g.window and (SDL_GetWindowFlags(g.window) & SDL_WINDOW_MAXIMIZED) != 0;
}

void MaximizeWindow() {
	if (g.window) SDL_MaximizeWindow(g.window);
}

void MinimizeWindow() {
	if (g.window) SDL_MinimizeWindow(g.window);
}

void RestoreWindow() {
	if (g.window) SDL_RestoreWindow(g.window);
}

bool IsWindowFullscreen() {
	return g.window and (SDL_GetWindowFlags(g.window) & SDL_WINDOW_FULLSCREEN) != 0;
}

void ToggleFullscreen() {
	if (g.window) SDL_SetWindowFullscreen(g.window, !IsWindowFullscreen());
}

void SetMouseCursor(int cursor) {
	if (cursor == g.currentCursorId) return;
	SDL_Cursor* next = SDL_CreateSystemCursor(static_cast<SDL_SystemCursor>(cursor));
	if (!next) return;
	SDL_SetCursor(next);
	if (g.activeCursor) SDL_DestroyCursor(g.activeCursor);
	g.activeCursor = next;
	g.currentCursorId = cursor;
}

bool IsCursorOnWindow() {
	return g.window and g.cursorOnWindow;
}

Vector2 GetMousePosition() {
	#ifdef SIMPLEUI_MOBILE
		return g.touch.pos;
	#else
		float x = 0.0f, y = 0.0f;
		SDL_GetMouseState(&x, &y);
		return { x, y };
	#endif
}

int GetWindowWidth() {
	int w = 0, h = 0;
	if (g.window) SDL_GetWindowSize(g.window, &w, &h);
	else { w = g.winW; h = g.winH; }
	return w;
}

int GetWindowHeight() {
	int w = 0, h = 0;
	if (g.window) SDL_GetWindowSize(g.window, &w, &h);
    else { w = g.winW; h = g.winH; }
	return h;
}

void SetWindowPosition(int x, int y) {
	if (g.window) SDL_SetWindowPosition(g.window, x, y);
}

Vector2 GetWindowPosition() {
	int x = 0, y = 0;
	if (g.window) SDL_GetWindowPosition(g.window, &x, &y);
	return { (float)x, (float)y };
}

void SetWindowSize(int width, int height) {
#ifndef SIMPLEUI_MOBILE
    if (!g.window) return;
	SDL_SetWindowSize(g.window, width, height);
	CoreResize(width, height);
#endif
}

void SetWindowMinSize(int width, int height) {
#ifndef SIMPLEUI_MOBILE
    if (g.window) SDL_SetWindowMinimumSize(g.window, width, height);
#endif
}

void SetWindowIcon(const Image& icon) {
#ifndef SIMPLEUI_MOBILE
    if (!g.window or !icon.data or icon.width <= 0 or icon.height <= 0) return;
	SDL_Surface* surf = SDL_CreateSurfaceFrom(
		icon.width,
		icon.height,
		SDL_PIXELFORMAT_RGBA32,
		icon.data,
		icon.width * 4
	);
	if (!surf) return;
	SDL_SetWindowIcon(g.window, surf);
	SDL_DestroySurface(surf);
#endif
}

void SetConfigFlags(unsigned int flags) {
	g.configFlags = flags;
}

void DestroyGLResources() {
	SIMPLEUI_CORE::Context& ctx = SIMPLEUI_CORE::g;

	SIMPLEUI_CORE::UnloadTexture(ctx.white);
	if (ctx.vao) {
		glDeleteVertexArrays(1, &ctx.vao);
		ctx.vao = 0;
	}
	if (ctx.vbo) {
		glDeleteBuffers(1, &ctx.vbo);
		ctx.vbo = 0;
	}
}

void CloseWindow() {
	if (g.activeCursor) {
		SDL_DestroyCursor(g.activeCursor);
		g.activeCursor = nullptr;
		g.currentCursorId = -1;
	}

	DestroyGLResources();

	if (g.ownsWindow) {
		if (g.glContext) {
			SDL_GL_DestroyContext(g.glContext);
			g.glContext = nullptr;
		}
		if (g.window) {
			SDL_StopTextInput(g.window);
			SDL_DestroyWindow(g.window);
			g.window = nullptr;
		}
		SDL_Quit();
	} else {
		g.window = nullptr;
		g.glContext = nullptr;
	}

	g.windowReady = false;
	g.shouldClose = false;
}

void StartTextInput(Rectangle inputArea) {
	if (!g.window) return;
	if (inputArea.width > 0 and inputArea.height > 0) {
		SDL_Rect r = { (int)inputArea.x, (int)inputArea.y, (int)inputArea.width, (int)inputArea.height };
		SDL_SetTextInputArea(g.window, &r, 0);
	}
	SDL_StartTextInput(g.window);
}

void StopTextInput() {
	if (!g.window) return;
	SDL_StopTextInput(g.window);
}

bool IsScreenKeyboardShown() {
	return g.window and SDL_ScreenKeyboardShown(g.window);
}

void InitWindow(int width, int height, const std::string& name) {
    g.ownsWindow = true;

	#ifdef SIMPLEUI_MOBILE
		SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
		SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
	#endif

	if (!SDL_Init(SDL_INIT_VIDEO)) {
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

	if (g.configFlags & FLAG_MSAA_4X_HINT) {
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
	}

	SDL_WindowFlags winFlags = SDL_WINDOW_OPENGL;
	if (g.configFlags & FLAG_FULLSCREEN_MODE)    winFlags |= SDL_WINDOW_FULLSCREEN;
	if (g.configFlags & FLAG_WINDOW_RESIZABLE)   winFlags |= SDL_WINDOW_RESIZABLE;
	if (g.configFlags & FLAG_WINDOW_UNDECORATED) winFlags |= SDL_WINDOW_BORDERLESS;
	if (g.configFlags & FLAG_WINDOW_HIDDEN)      winFlags |= SDL_WINDOW_HIDDEN;
	if (g.configFlags & FLAG_WINDOW_MINIMIZED)   winFlags |= SDL_WINDOW_MINIMIZED;
	if (g.configFlags & FLAG_WINDOW_MAXIMIZED)   winFlags |= SDL_WINDOW_MAXIMIZED;
	if (g.configFlags & FLAG_WINDOW_TOPMOST)     winFlags |= SDL_WINDOW_ALWAYS_ON_TOP;
	if (g.configFlags & FLAG_WINDOW_TRANSPARENT) winFlags |= SDL_WINDOW_TRANSPARENT;
	if (g.configFlags & FLAG_WINDOW_HIGHDPI)     winFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    #ifdef SIMPLEUI_MOBILE
        SDL_DisplayID display = SDL_GetPrimaryDisplay();
        const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
        if (mode) {
            width = mode->w;
            height = mode->h;
        }
        winFlags |= SDL_WINDOW_RESIZABLE;
    #endif

    g.window = SDL_CreateWindow(name.c_str(), width, height, winFlags);

    int actualW = 0, actualH = 0;
    SDL_GetWindowSize(g.window, &actualW, &actualH);
    if (actualW > 0 and actualH > 0) {
        g.winW = actualW;
        g.winH = actualH;
    }
	if (!g.window) {
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		SDL_Quit();
		return;
	}

	g.glContext = SDL_GL_CreateContext(g.window);
	if (!g.glContext) {
		std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
		SDL_DestroyWindow(g.window);
		g.window = nullptr;
		SDL_Quit();
		return;
	}

	SDL_GL_MakeCurrent(g.window, g.glContext);
	SDL_GL_SetSwapInterval((g.configFlags & FLAG_VSYNC_HINT) ? 1 : 0);

	if (!SUI_GLAD_LOAD((GLADloadfunc)SDL_GL_GetProcAddress)) {
		std::fprintf(stderr, "gladLoadGL failed\n");
		CloseWindow();
		return;
	}

	std::cout << glGetString(GL_VERSION) << std::endl;

	#ifndef GLES30
		if (g.configFlags & FLAG_MSAA_4X_HINT) {
			glEnable(GL_MULTISAMPLE);
		}
	#endif

	if (!InitCore(width, height)) {
		CloseWindow();
		return;
	}
	CoreResize(width, height);

	SDL_StartTextInput(g.window);
	g.cursorOnWindow = (SDL_GetWindowFlags(g.window) & SDL_WINDOW_MOUSE_FOCUS) != 0;
	g.lastFrameTimeNS = SDL_GetTicksNS();
	g.frameTime = 0.0f;
	g.shouldClose = false;
	g.windowReady = true;
}

void restoreGPUcontext() {
	g.white = {};
	g.vao = 0;
	g.vbo = 0;
	g.userProgram = 0;
	g.lastGLError = GL_NO_ERROR;

	if (!g.window) return;

	std::fprintf(stdout, "restoreGPUcontext: context restore started: %s\n");

	if (g.ownsWindow) {
		if (g.glContext) {
			SDL_GL_DestroyContext(g.glContext);
			g.glContext = nullptr;
		}

		g.glContext = SDL_GL_CreateContext(g.window);
		if (!g.glContext) {
			std::fprintf(stderr, "restoreGPUcontext: SDL_GL_CreateContext failed: %s\n", SDL_GetError());
			return;
		}
		if (!SDL_GL_MakeCurrent(g.window, g.glContext)) {
			std::fprintf(stderr, "restoreGPUcontext: SDL_GL_MakeCurrent failed: %s\n", SDL_GetError());
			return;
		}
		SDL_GL_SetSwapInterval((g.configFlags & FLAG_VSYNC_HINT) ? 1 : 0);
	} else {
		g.glContext = SDL_GL_GetCurrentContext();
		if (!g.glContext) return;
	}

	if (!SUI_GLAD_LOAD((GLADloadfunc)SDL_GL_GetProcAddress)) {
		std::fprintf(stderr, "restoreGPUcontext: glad reload failed\n");
		return;
	}

	int w = 0, h = 0;
	SDL_GetWindowSize(g.window, &w, &h);
	if (w <= 0 or h <= 0) {
		w = g.winW;
		h = g.winH;
	}

	if (!InitCore(w, h)) return;
	CoreResize(w, h);

	g.lastFrameTimeNS = SDL_GetTicksNS();
	g.frameTime = 0.0f;
}

bool WindowShouldClose() {
	return g.shouldClose or !g.window;
}

float GetFrameTime() {
	return g.frameTime;
}

void SetTargetFPS(int q) {
	g.targetFPS = q > 0 ? q : 0;
}

int GetCurrentMonitor() {
	if (g.window) return (int)SDL_GetDisplayForWindow(g.window);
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
		g.clipboard.clear();
		return "";
	}
	g.clipboard = raw;
	SDL_free(raw);
	return g.clipboard.c_str();
}

}