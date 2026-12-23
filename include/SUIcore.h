#pragma once
#include <SDL3/SDL.h>

#if defined(SDL_PLATFORM_ANDROID) or defined(SDL_PLATFORM_IOS)
	#ifndef SIMPLEUI_MOBILE
		#define SIMPLEUI_MOBILE 1
    #endif
#include <SDL3/SDL_main.h>
#endif

#if defined(SIMPLEUI_MOBILE) and !defined(GLES30)
	#define GLES30 1
#endif

#ifdef GLES30
	#include <glad/gles2.h>
	#define SUI_GLAD_LOAD(f) gladLoadGLES2(f)
#else
	#include <glad/gl.h>
	#define SUI_GLAD_LOAD(f) gladLoadGL(f)
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <string>
#include <atomic>
#include <mutex>
#include <unordered_map>

#include <vector>
#include <iostream>

#ifdef SDL_PLATFORM_ANDROID
	#define SIMPLEUI_ANDROID 1
#endif

#ifdef SDL_PLATFORM_IOS
	#define SIMPLEUI_IOS 1
#endif

#ifndef PI
    #define PI 3.14159265358979323846f
#endif

#ifndef DEG2RAD
    #define DEG2RAD (PI/180.0f)
#endif

#ifndef RAD2DEG
    #define RAD2DEG (180.0f/PI)
#endif

#include <iostream>
#include <sstream>

#ifdef _WIN32
	#ifndef _WIN32_WINNT
		#define _WIN32_WINNT 0x0600
	#endif
	#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif
	#include <windows.h>
#endif

namespace SIMPLEUI_LOG {
	enum Level : int { Debug, Info, Warn, Error };

	inline Level& level() {
		static Level value = Debug;
		return value;
	}

	inline bool& ansiColorsEnabled() {
		static bool value = [] {
			#ifdef _WIN32
				const char* wt = std::getenv("WT_SESSION");
				const char* conv = std::getenv("ConEmuANSI");
				const char* ansi = std::getenv("ANSICON");
				if (wt or (conv and _stricmp(conv, "ON") == 0) or ansi) return true;
				const char* term = std::getenv("TERM");
				return term and _stricmp(term, "xterm") == 0;
			#else
				const char* term = std::getenv("TERM");
				if (!term) return true;
				return _stricmp(term, "dumb") != 0;
			#endif
		}();
		return value;
	}

	inline void enableAnsiColors(bool enabled = true) { ansiColorsEnabled() = enabled; }

	inline const char* colorFor(Level lvl) {
		if (!ansiColorsEnabled()) return "";
		switch (lvl) {
			case Error: return "\x1b[1;31m";
			case Warn:  return "\x1b[33m";
			case Info:  return "\x1b[36m";
			default:    return "\x1b[90m";
		}
	}

	inline const char* resetColor() {
		return ansiColorsEnabled() ? "\x1b[0m" : "";
	}

	inline void initConsoleColors() {
		#ifdef _WIN32
			if (!ansiColorsEnabled()) return;
			HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
			if (hOut == INVALID_HANDLE_VALUE) return;
			DWORD mode = 0;
			if (!GetConsoleMode(hOut, &mode)) return;
			if (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) return;
			SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
		#endif
	}

	inline void print(Level lvl, const std::ostringstream& oss) {
		if (lvl < level()) return;

		static constexpr const char* prefix[] = { "[debug] ", "[info] ", "[warn] ", "[error] " };
		initConsoleColors();
		std::cout << colorFor(lvl) << prefix[lvl] << resetColor();
		std::cout << oss.str() << std::endl;
	}
}

#define SUI_LOG(lvl, expr) do { std::ostringstream _oss; _oss << expr; SIMPLEUI_LOG::print(lvl, _oss); } while (0)

namespace SIMPLEUI_CORE {

enum MouseButton : int {
    MOUSE_NONE = -1,
    MOUSE_BUTTON_LEFT = 0,
    MOUSE_BUTTON_RIGHT = 1,
    MOUSE_BUTTON_MIDDLE = 2,
    MOUSE_BUTTON_COUNT = 3
};

enum ConfigFlags : unsigned int {
	FLAG_VSYNC_HINT          = 1u << 0,
	FLAG_FULLSCREEN_MODE     = 1u << 1,
	FLAG_WINDOW_RESIZABLE    = 1u << 2,
	FLAG_WINDOW_UNDECORATED  = 1u << 3,
	FLAG_WINDOW_HIDDEN       = 1u << 4,
	FLAG_WINDOW_MINIMIZED    = 1u << 5,
	FLAG_WINDOW_MAXIMIZED    = 1u << 6,
	FLAG_WINDOW_TOPMOST      = 1u << 7,
	FLAG_WINDOW_TRANSPARENT  = 1u << 8,
	FLAG_WINDOW_HIGHDPI      = 1u << 9,
	FLAG_MSAA_4X_HINT        = 1u << 10
};

enum KeyboardKey : int {
	KEY_NULL = SDL_SCANCODE_UNKNOWN,

	KEY_APOSTROPHE = SDL_SCANCODE_APOSTROPHE,
	KEY_COMMA = SDL_SCANCODE_COMMA,
	KEY_MINUS = SDL_SCANCODE_MINUS,
	KEY_PERIOD = SDL_SCANCODE_PERIOD,
	KEY_SLASH = SDL_SCANCODE_SLASH,

	KEY_ZERO = SDL_SCANCODE_0,
	KEY_ONE = SDL_SCANCODE_1,
	KEY_TWO = SDL_SCANCODE_2,
	KEY_THREE = SDL_SCANCODE_3,
	KEY_FOUR = SDL_SCANCODE_4,
	KEY_FIVE = SDL_SCANCODE_5,
	KEY_SIX = SDL_SCANCODE_6,
	KEY_SEVEN = SDL_SCANCODE_7,
	KEY_EIGHT = SDL_SCANCODE_8,
	KEY_NINE = SDL_SCANCODE_9,

	KEY_SEMICOLON = SDL_SCANCODE_SEMICOLON,
	KEY_EQUAL = SDL_SCANCODE_EQUALS,

	KEY_A = SDL_SCANCODE_A,
	KEY_B = SDL_SCANCODE_B,
	KEY_C = SDL_SCANCODE_C,
	KEY_D = SDL_SCANCODE_D,
	KEY_E = SDL_SCANCODE_E,
	KEY_F = SDL_SCANCODE_F,
	KEY_G = SDL_SCANCODE_G,
	KEY_H = SDL_SCANCODE_H,
	KEY_I = SDL_SCANCODE_I,
	KEY_J = SDL_SCANCODE_J,
	KEY_K = SDL_SCANCODE_K,
	KEY_L = SDL_SCANCODE_L,
	KEY_M = SDL_SCANCODE_M,
	KEY_N = SDL_SCANCODE_N,
	KEY_O = SDL_SCANCODE_O,
	KEY_P = SDL_SCANCODE_P,
	KEY_Q = SDL_SCANCODE_Q,
	KEY_R = SDL_SCANCODE_R,
	KEY_S = SDL_SCANCODE_S,
	KEY_T = SDL_SCANCODE_T,
	KEY_U = SDL_SCANCODE_U,
	KEY_V = SDL_SCANCODE_V,
	KEY_W = SDL_SCANCODE_W,
	KEY_X = SDL_SCANCODE_X,
	KEY_Y = SDL_SCANCODE_Y,
	KEY_Z = SDL_SCANCODE_Z,

	KEY_LEFT_BRACKET = SDL_SCANCODE_LEFTBRACKET,
	KEY_BACKSLASH = SDL_SCANCODE_BACKSLASH,
	KEY_RIGHT_BRACKET = SDL_SCANCODE_RIGHTBRACKET,
	KEY_GRAVE = SDL_SCANCODE_GRAVE,

	KEY_ESCAPE = SDL_SCANCODE_ESCAPE,
	KEY_ENTER = SDL_SCANCODE_RETURN,
	KEY_TAB = SDL_SCANCODE_TAB,
	KEY_BACKSPACE = SDL_SCANCODE_BACKSPACE,
	KEY_INSERT = SDL_SCANCODE_INSERT,
	KEY_DELETE = SDL_SCANCODE_DELETE,

	KEY_RIGHT = SDL_SCANCODE_RIGHT,
	KEY_LEFT = SDL_SCANCODE_LEFT,
	KEY_DOWN = SDL_SCANCODE_DOWN,
	KEY_UP = SDL_SCANCODE_UP,

	KEY_PAGE_UP = SDL_SCANCODE_PAGEUP,
	KEY_PAGE_DOWN = SDL_SCANCODE_PAGEDOWN,
	KEY_HOME = SDL_SCANCODE_HOME,
	KEY_END = SDL_SCANCODE_END,

	KEY_CAPS_LOCK = SDL_SCANCODE_CAPSLOCK,
	KEY_SCROLL_LOCK = SDL_SCANCODE_SCROLLLOCK,
	KEY_NUM_LOCK = SDL_SCANCODE_NUMLOCKCLEAR,
	KEY_PRINT_SCREEN = SDL_SCANCODE_PRINTSCREEN,
	KEY_PAUSE = SDL_SCANCODE_PAUSE,

	KEY_F1 = SDL_SCANCODE_F1,
	KEY_F2 = SDL_SCANCODE_F2,
	KEY_F3 = SDL_SCANCODE_F3,
	KEY_F4 = SDL_SCANCODE_F4,
	KEY_F5 = SDL_SCANCODE_F5,
	KEY_F6 = SDL_SCANCODE_F6,
	KEY_F7 = SDL_SCANCODE_F7,
	KEY_F8 = SDL_SCANCODE_F8,
	KEY_F9 = SDL_SCANCODE_F9,
	KEY_F10 = SDL_SCANCODE_F10,
	KEY_F11 = SDL_SCANCODE_F11,
	KEY_F12 = SDL_SCANCODE_F12,
	KEY_F13 = SDL_SCANCODE_F13,
	KEY_F14 = SDL_SCANCODE_F14,
	KEY_F15 = SDL_SCANCODE_F15,
	KEY_F16 = SDL_SCANCODE_F16,
	KEY_F17 = SDL_SCANCODE_F17,
	KEY_F18 = SDL_SCANCODE_F18,
	KEY_F19 = SDL_SCANCODE_F19,
	KEY_F20 = SDL_SCANCODE_F20,
	KEY_F21 = SDL_SCANCODE_F21,
	KEY_F22 = SDL_SCANCODE_F22,
	KEY_F23 = SDL_SCANCODE_F23,
	KEY_F24 = SDL_SCANCODE_F24,

	KEY_KP_0 = SDL_SCANCODE_KP_0,
	KEY_KP_1 = SDL_SCANCODE_KP_1,
	KEY_KP_2 = SDL_SCANCODE_KP_2,
	KEY_KP_3 = SDL_SCANCODE_KP_3,
	KEY_KP_4 = SDL_SCANCODE_KP_4,
	KEY_KP_5 = SDL_SCANCODE_KP_5,
	KEY_KP_6 = SDL_SCANCODE_KP_6,
	KEY_KP_7 = SDL_SCANCODE_KP_7,
	KEY_KP_8 = SDL_SCANCODE_KP_8,
	KEY_KP_9 = SDL_SCANCODE_KP_9,

	KEY_KP_PERIOD = SDL_SCANCODE_KP_PERIOD,
	KEY_KP_DIVIDE = SDL_SCANCODE_KP_DIVIDE,
	KEY_KP_MULTIPLY = SDL_SCANCODE_KP_MULTIPLY,
	KEY_KP_MINUS = SDL_SCANCODE_KP_MINUS,
	KEY_KP_PLUS = SDL_SCANCODE_KP_PLUS,
	KEY_KP_ENTER = SDL_SCANCODE_KP_ENTER,
	KEY_KP_EQUALS = SDL_SCANCODE_KP_EQUALS,

	KEY_LEFT_CONTROL = SDL_SCANCODE_LCTRL,
	KEY_LEFT_SHIFT = SDL_SCANCODE_LSHIFT,
	KEY_LEFT_ALT = SDL_SCANCODE_LALT,
	KEY_LEFT_GUI = SDL_SCANCODE_LGUI,

    KEY_SPACE = SDL_SCANCODE_SPACE,

	KEY_RIGHT_CONTROL = SDL_SCANCODE_RCTRL,
	KEY_RIGHT_SHIFT = SDL_SCANCODE_RSHIFT,
	KEY_RIGHT_ALT = SDL_SCANCODE_RALT,
	KEY_RIGHT_GUI = SDL_SCANCODE_RGUI,

	KEY_APPLICATION = SDL_SCANCODE_APPLICATION,
	KEY_MENU = SDL_SCANCODE_MENU,
	KEY_POWER = SDL_SCANCODE_POWER,

	KEY_MUTE = SDL_SCANCODE_MUTE,
	KEY_VOLUME_UP = SDL_SCANCODE_VOLUMEUP,
	KEY_VOLUME_DOWN = SDL_SCANCODE_VOLUMEDOWN,

	KEY_AUDIO_NEXT = SDL_SCANCODE_MEDIA_NEXT_TRACK,
	KEY_AUDIO_PREV = SDL_SCANCODE_MEDIA_PREVIOUS_TRACK,
	KEY_AUDIO_STOP = SDL_SCANCODE_MEDIA_STOP,
	KEY_AUDIO_PLAY = SDL_SCANCODE_MEDIA_PLAY,

	KEY_MEDIA_SELECT = SDL_SCANCODE_MEDIA_SELECT,

	KEY_AC_SEARCH = SDL_SCANCODE_AC_SEARCH,
	KEY_AC_HOME = SDL_SCANCODE_AC_HOME,
	KEY_AC_BACK = SDL_SCANCODE_AC_BACK,
	KEY_AC_FORWARD = SDL_SCANCODE_AC_FORWARD,
	KEY_AC_STOP = SDL_SCANCODE_AC_STOP,
	KEY_AC_REFRESH = SDL_SCANCODE_AC_REFRESH,
	KEY_AC_BOOKMARKS = SDL_SCANCODE_AC_BOOKMARKS
};

struct Vector2 { 
    float x;
    float y;
};

struct Vector3 { 
    float x;
    float y;
    float z;
};

struct Vector4 { 
    float x;
    float y;
    float z;
    float w;
};

typedef struct Matrix {
    float m0, m4, m8, m12;
    float m1, m5, m9, m13;
    float m2, m6, m10, m14;
    float m3, m7, m11, m15;
} Matrix;

struct Rectangle { 
    float x;
    float y;
    float width;
    float height;
};

struct Color { 
    uint8_t r, g, b, a; 
};

constexpr Color WHITE = { 255, 255, 255, 255 };
constexpr Color BLANK = { 0, 0, 0, 0 };

struct Image { 
    void* data; 
    int width, height; 
};

struct Texture { 
    GLuint id;
    int width, height;
    int mipmaps = 1;
};

struct RenderTexture { 
    GLuint id; 
    Texture texture; 
};

struct Shader { 
    GLuint id; 
};

enum TextureFilter { 
    FILTER_POINT,
    FILTER_BILINEAR 
};
enum TextureWrap { WRAP_REPEAT, WRAP_CLAMP };
enum BlendMode { BLEND_ALPHA, BLEND_ADDITIVE, BLEND_MULTIPLIED, BLEND_REPLACE, BLEND_CUSTOM_SEPARATE };
enum UniformType { UNIFORM_FLOAT, UNIFORM_VEC2, UNIFORM_VEC3, UNIFORM_VEC4, UNIFORM_INT, UNIFORM_MAT4 };

struct BlendState {
	GLenum srcRGB, dstRGB, srcA, dstA, eqRGB, eqA;
	bool enabled;
};

struct QueuedEvent {
    SDL_Event e;
    std::string text;
};

struct GLStateBackup {
	GLint program;
	GLint vao;
	GLint arrayBuffer;
	GLint fbo;
	GLint activeTexture;
	GLint texture2D;
	GLint viewport[4];
	GLint scissorBox[4];
	GLint blendSrcRGB;
	GLint blendDstRGB;
	GLint blendSrcAlpha;
	GLint blendDstAlpha;
	GLint blendEqRGB;
	GLint blendEqAlpha;
	GLboolean blend;
	GLboolean depthTest;
	GLboolean cullFace;
	GLboolean scissorTest;
};

struct Context {
    GLStateBackup stateBackup;
	int winW = 0, winH = 0;
	int fbW = 0, fbH = 0;
	float mvp[16] = {};
	BlendMode blend = BLEND_ALPHA;
	BlendState custom = { GL_ONE, GL_ZERO, GL_ONE, GL_ZERO, GL_FUNC_ADD, GL_FUNC_ADD, true };
	GLuint userProgram = 0;
	GLuint vao = 0, vbo = 0;
	Texture white = {};
	std::function<void()> flush = [] {};

	SDL_Window* window = nullptr;
	SDL_GLContext glContext = nullptr;
	SDL_Cursor* activeCursor = nullptr;
	int currentCursorId = -1;

	GLenum lastGLError = GL_NO_ERROR;

	#ifdef SIMPLEUI_MOBILE
		bool inBackground = false;
		bool lowMemoryWarning = false;
		std::function<void()> onLowMemory = [] {};

		struct TouchState {
			SDL_FingerID activeFinger = 0;
			bool active = false;
			bool pressed = false;
			bool released = false;
			bool dragging = false;
			Vector2 pos = { 0, 0 };
			Vector2 startPos = { 0, 0 };
			Vector2 delta = { 0, 0 };
			float dragThreshold = 10.0f;
		};
		TouchState touch;

		std::string imeComposition;
		int imeCursor = 0;
		int imeSelectionLen = 0;

		bool needsGpuReload = false; // true means gpu context was dead 
	#endif

	unsigned int configFlags = 0;
	bool windowReady = false;
	bool shouldClose = false;
	bool cursorOnWindow = false;

	bool mouseDown[MOUSE_BUTTON_COUNT] = {};
	bool mousePressed[MOUSE_BUTTON_COUNT] = {};
	bool mouseReleased[MOUSE_BUTTON_COUNT] = {};
	Vector2 mouseWheel = { 0,0 };

	bool keyDown[SDL_SCANCODE_COUNT] = {};
	bool keyRepeated[SDL_SCANCODE_COUNT] = {};
	bool keyPressed[SDL_SCANCODE_COUNT] = {};
	std::deque<int> charQueue;

	std::mutex eventMutex;
	std::deque<QueuedEvent> pendingEvents;
	Vector2 mousePos = { 0, 0 };

	std::string clipboard;
	uint64_t lastFrameTimeNS = 0;
	float frameTime = 0.0f;
	int targetFPS = 0;

    bool ownsWindow = false;
};

inline std::unordered_map<SDL_WindowID, Context*> _windowOwners;
inline std::mutex _contextCoreManagementMutex;
inline std::atomic<int> _currentIncrementalCoreContextID = 0; 
inline std::unordered_map<int, Context*> _CoreContexts;
thread_local inline Context* _currentCoreContextPointer = nullptr;
Context* GetCurrentCoreContext();
int CreateCoreContext();
void SetCoreContext(int);
void DeleteCoreContext(int);

void OrthoYDown(float* m, float w, float h);
void OrthoYUp(float* m, float w, float h);
const std::string& AssetBasePath();
bool IsAbsolutePath(const std::string& p);
bool ReadAsset(const std::string& path, std::vector<unsigned char>& out);
Image GenImageFromBytes(const void* bytes, int w, int h, int channels);
Image GenImageColor(int w, int h, Color c);
bool ImageTypeSupported(const char* t);
Image LoadImageFromMemory(const char* fileType, const unsigned char* fileData, int dataSize);
Image LoadImage(const char* fileName);
void UnloadImage(Image& img);
Image ImageCopy(const Image& img);
GLenum CheckGLError(const char* where = nullptr);
#ifndef GLES30
	void SetTextureFilter(const Texture& t, TextureFilter f);
	int MipLevelCount(int w, int h);
	void GenTextureMipmaps(Texture& t);
	void GenTextureMipmaps(RenderTexture& rt);
	void SetTextureWrap(const Texture& t, TextureWrap w);
	Texture LoadTextureFromImage(const Image& img);
	void UnloadTexture(Texture& t);
	Image LoadImageFromTexture(const Texture& t);
	RenderTexture LoadRenderTexture(int w, int h);
	void UnloadRenderTexture(RenderTexture& rt);
	void ClearRegion(const RenderTexture& rt, Rectangle r);
#else
	constexpr int TextureEditUnit = 15;
	struct TextureEdit {
		explicit TextureEdit(GLuint id) {
			glActiveTexture(GL_TEXTURE0 + TextureEditUnit);
			glBindTexture(GL_TEXTURE_2D, id);
		}
		~TextureEdit() {
			glActiveTexture(GL_TEXTURE0);
		}
	};
	void ApplyTextureFilter(const Texture& t, TextureFilter f);
	void ApplyTextureWrap(TextureWrap w);
	void SetTextureFilter(const Texture& t, TextureFilter f);
	void SetTextureWrap(const Texture& t, TextureWrap w);
	int MipLevelCount(int w, int h);
	void GenTextureMipmaps(Texture& t);
	void GenTextureMipmaps(RenderTexture& rt);
	Texture LoadTextureFromImage(const Image& img);
	void UnloadTexture(Texture& t);
	Image LoadImageFromTexture(const Texture& t);
	void CopyTextureRegion(GLuint srcId, GLuint dstId, int dstX, int dstY, int w, int h);
	void ClearColorBuffer(GLuint fbo);
	RenderTexture LoadRenderTexture(int w, int h);
	void UnloadRenderTexture(RenderTexture& rt);
	void ClearRegion(const RenderTexture& rt, Rectangle r);
#endif
BlendState BlendStateFor(BlendMode m);
void ApplyBlend();
void SetBlendFactorsSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcA, GLenum dstA, GLenum eqRGB, GLenum eqA);
void BeginBlendMode(BlendMode m);
void EndBlendMode();
void BeginTextureMode(const RenderTexture& rt);
void EndTextureMode();
void BeginShaderMode(Shader s);
void EndShaderMode();
GLuint CompileStage(GLenum type, const char* src);
Shader LoadShaderFromMemory(const char* vs, const char* fs);
void UnloadShader(Shader& s);
int GetShaderLocation(Shader s, const char* name);
struct Vertex { float x, y, u, v; uint8_t r, g, b, a; };
bool InitCore(int w, int h);
MouseButton MapSDLMouseButton(uint8_t btn);
void CoreResize(int w, int h);
int GetCodepoint(const char* text, int* codepointSize);
void ResetFrameInput();
void ProcessEvent(const SDL_Event& e);
void PollEvents();
GLStateBackup SaveGLState();
void RestoreGLState(const GLStateBackup& s);
void BeginOverlay(int winW, int winH, int fbW, int fbH, float dt);
void EndOverlay();
void DebugKillGLContext();
void BeginDrawing();
void ClearBackground(Color c);
void EndDrawing();
void UpdateTextureRec(const Texture& t, Rectangle r, const void* rgba);
void UpdateTexture(const Texture& t, const void* rgba);
int* LoadCodepoints(const char* text, int* count);
void UnloadCodepoints(int* codepoints);
const char* CodepointToUTF8(int codepoint, int* utf8Size);
Color ColorLerp(Color a, Color b, float t);
Color ColorFromHSV(float hue, float saturation, float value);
bool IsMouseButtonPressed(MouseButton t);
bool IsMouseButtonDown(MouseButton t);
bool IsMouseButtonUp(MouseButton t);
bool IsMouseButtonReleased(MouseButton t);
bool IsKeyPressed(int key);
bool IsKeyDown(int key);
bool IsKeyRepeated(int key);
int GetCharPressed();
bool IsDragging();
float GetMouseWheelMoveY();
float GetMouseWheelMoveX();
bool IsWindowReady();
bool IsWindowMaximized();
void MaximizeWindow();
void MinimizeWindow();
void RestoreWindow();
bool IsWindowFullscreen();
void ToggleFullscreen();
void SetMouseCursor(int cursor);
bool IsCursorOnWindow();
Vector2 GetMousePosition();
int GetWindowWidth();
int GetWindowHeight();
void SetWindowPosition(int x, int y);
Vector2 GetWindowPosition();
void SetWindowSize(int width, int height);
void SetWindowMinSize(int width, int height);
void SetWindowIcon(const Image& icon);
void SetConfigFlags(unsigned int flags);
void DestroyGLResources();
void CloseWindow();
void StartTextInput(Rectangle inputArea = { 0, 0, 0, 0 });
void StopTextInput();
bool IsScreenKeyboardShown();
void InitWindow(int width, int height, const std::string& name);
void restoreGPUcontext();
bool WindowShouldClose();
float GetFrameTime();
void SetTargetFPS(int q);
int GetCurrentMonitor();
int GetMonitorRefreshRate(int monitor);
const char* GetClipboardText();
bool IsWindowVisible();
bool IsWindowFocused();

// Makes thread sleep for N milliseconds (basic 50) and wakes up on user event. Returns true if woke up by user input, returns false if woke up after the timer
bool WaitForEvent(int milliseconds = 50);
void PushEvent(Context* c, const SDL_Event& e);

}