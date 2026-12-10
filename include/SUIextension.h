#pragma once
#include <simpleUI.h>

enum GraphDisplayType {
	GRAPH_LINEAR = 0, // Default linear graph where lines going from i value to i+1 value
	GRAPH_COLUMNAR // Columnar graph style where values displays with rectangles
};

class GraphBuilder : public Object2D {
	constexpr static const char* DefaultName = "GraphBuilder";
	constexpr static InstanceType DefaultClass = GRAPHBUILDER;
	constexpr static float textureAspect = 1.1f;

	class GraphSequence {
	public:
		const size_t id = 0;
		std::string name;

		std::vector<long double> sequence;
		long double smallest = 1e300L;
		long double biggest = -1e300L;
		SIMPLEUI_CORE::Color color = { 255, 0, 0, 255 };
		int thickness = 3;

		GraphSequence() = delete;
		GraphSequence(size_t id, const std::string& name);
		GraphSequence(const GraphSequence& other);
	};

	size_t seqID = 0;

	AtlasTexture cachedTexture{};
	SIMPLEUI_CORE::Vector2 textureSize{};

	AtlasTexture cachedMin{};
	SIMPLEUI_CORE::Vector2 textureSizeMin{};
	std::string strMin;
	SIMPLEUI_CORE::Vector3 textParamsMin{};

	AtlasTexture cachedMax{};
	SIMPLEUI_CORE::Vector2 textureSizeMax{};
	std::string strMax;
	SIMPLEUI_CORE::Vector3 textParamsMax{};

	int ScaleSizeOfY = 4;
	int FontFaceIndex = 0;

	std::unordered_map<size_t, GraphSequence*> sequences;
	bool GraphDirty = false;
	bool hasValidRange = false;

	static void refreshAtlasMipmaps(Atlas* atlas);
	void updateTexture();
	void updateLeftLabelTexture(
		AtlasTexture& cached,
		SIMPLEUI_CORE::Vector2& texSize,
		SIMPLEUI_CORE::Vector3& textParams,
		std::string& str,
		long double value,
		const std::function<std::string(long double)>& filter,
		TextAnchorEnum anchor
	);
	void updateGlobalMinMax();

	int lS = 0;
	float lR = 0.0f;
	size_t lC = 0;
	GraphDisplayType lG = GraphDisplayType::GRAPH_LINEAR;
	bool lIX = false;
	bool lIY = false;
	bool FilterChanged = true;
	OffsetScale lastLeft = { 0, 0 };
	SIMPLEUI_CORE::Vector2 lastLeftFull = { 0.0f, 0.0f };
	long double lastMin = 1e300L;
	long double lastMax = -1e300L;

	long double minimalGraphValue = 0.0L;
	long double maximalGraphValue = 0.0L;

	std::function<std::string(long double)> textFilterMin = [](long double v) { return std::to_string(static_cast<long>(v)); };
	std::function<std::string(long double)> textFilterMax = [](long double v) { return std::to_string(static_cast<long>(v)); };
protected:
	GraphBuilder(bool a);
	GraphBuilder(Instance* p);
	~GraphBuilder() override;
	GraphBuilder() = delete;

public:
	void SetSequenceColor(size_t id, SIMPLEUI_CORE::Color c);
	void SetSequenceThickness(size_t id, int t);
	size_t CreateSequence(const std::string& name = "");
	void RemoveSequence(size_t id);
	void AddValueToSequence(size_t id, long double value);
	void RemoveValueFromSequence(size_t id, long double value);
	void RemoveIndexFromSequence(size_t id, size_t index);
	long double GetMaxValue(size_t seqID);
	long double GetMinValue(size_t seqID);
	SIMPLEUI_CORE::Color GetColor(size_t seqID);
	int GetThickness(size_t seqID);
	const std::vector<long double>& GetSequenceValues(size_t id) const;
	void MinimalValueToTextFunction(std::function<std::string(long double)> f);
	void MaximalValueToTextFunction(std::function<std::string(long double)> f);

	GraphDisplayType GraphType = GraphDisplayType::GRAPH_LINEAR;
	int Spacing = 0;
	float ColumnsRoundness = 0.0f;
	size_t ColumnarDisplayID = 0;

	OffsetScale SizeOfLeftInfo = { 0, 0 };
	SUI_Text FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
	SIMPLEUI_CORE::Color TextColor = { 255, 255, 255, 255 };
	bool AutoColorForColumnar = true;
	bool IndependentValuesX = false;
	bool IndependentValuesY = false;
	bool RoundTextures = false;

	void Draw() override;
	GraphBuilder* Clone() const override;
	static GraphBuilder* New(Instance* parent = nullptr);
};

class ToggleSwitcher : public Object2D {
	constexpr static const char* DefaultName = "ToggleSwitcher";
	constexpr static InstanceType DefaultClass = TOGGLESWITCHER;

	bool Value = false;
	float currentSliderPos = 0;
	std::function<void(Instance*, bool)> func = [](Instance* t, bool _) {};

	void _setValue(bool v);
	void checkClick();
protected:
	ToggleSwitcher(bool a);
	ToggleSwitcher(Instance* p);
	~ToggleSwitcher() override = default;
	ToggleSwitcher() = delete;
public:
	float AnimationSpeed = 0.3;									// 0 means instant toggle
	bool Enabled = true;										// Allows user to click
	bool ClickOnSlider = false;									// true means click will toggle value only if click on slider | false means any on-object click will toggle value
	Animate::Function AnimationFunction = Animate::Linear;
	Animate::Ease AnimationEase = Animate::In;
	MouseButtonType ButtonType = MOUSE_LEFT;	// Which button will toggle switcher
	SIMPLEUI_CORE::Color SliderColor = { 130,130,130,255 };
	SIMPLEUI_CORE::Color SliderBorderColor = { 0,0,0,255 };
	float SliderBorderTransparency = 0;
	float SliderTransparency = 0;
	int SliderBorderThickness = 0;

	bool GetValue() const;
	void SetValue(bool v);
	void OnToggle(std::function<void(Instance*, bool)> f);
	void Draw() override;
	void Update(bool posOrSizeChanged) override;
	ToggleSwitcher* Clone() const override;
	static ToggleSwitcher* New(Instance* parent = nullptr);
};

struct CheckBoxItemVisual {
	SIMPLEUI_CORE::Color TrueButtonColor = { 130,130,130,255 };
	SIMPLEUI_CORE::Color TrueButtonBorderColor = { 130,130,130,255 };
	float TrueButtonBorderTransparency = 0;
	float TrueButtonTransparency = 0;
	int TrueButtonBorderThickness = 4;

	SIMPLEUI_CORE::Color FalseButtonColor = { 130,130,130,255 };
	SIMPLEUI_CORE::Color FalseButtonBorderColor = { 130,130,130,255 };
	float FalseButtonBorderTransparency = 0;
	float FalseButtonTransparency = 1;
	int FalseButtonBorderThickness = 2;
};

class CheckBox : public Object2D {
	constexpr static const char* DefaultName = "CheckBox";
	constexpr static InstanceType DefaultClass = CHECKBOX;
	constexpr static float textureAspect = 1.1;

	int buttonLastID = 0;

	struct button {
		int id = -1;
		bool Value = false;
		Animate::SafeAnimation* anim = nullptr;
		std::string Text = "Item";
		std::string FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
		SIMPLEUI_CORE::Color TextColor = { 255,255,255,255 };
		CheckBoxItemVisual Visual;
		SIMPLEUI_CORE::Vector2 textSize{};

		AtlasTexture tex{};
		bool textDirty = false;

		SIMPLEUI_CORE::Color ButtonColor = { 130,130,130,255 };
		SIMPLEUI_CORE::Color ButtonBorderColor = { 0,0,0,255 };
		float ButtonBorderTransparency = 0;
		float ButtonTransparency = 0;
		int ButtonBorderThickness = 4;

		Animate::SafeAnimation* anim1 = nullptr;
		Animate::SafeAnimation* anim2 = nullptr;
		Animate::SafeAnimation* anim3 = nullptr;
		Animate::SafeAnimation* anim4 = nullptr;
		Animate::SafeAnimation* anim5 = nullptr;
	};

	std::vector<button> buttons;

	bool lA = true;
	SIMPLEUI_CORE::Vector2 LastTextAreaSize = { 0.0f, 0.0f };
	std::function<void(Instance*, int, bool)> func = [](Instance* t, int id, bool value) {};

	void AnimateButton(button& b, bool value);
	void checkClick();
	void RedrawText(button& but, SIMPLEUI_CORE::Vector2 targetSize);
protected:
	CheckBox(bool a);
	CheckBox(Instance* p);
	~CheckBox() override;
	CheckBox() = delete;
public:
	float AnimationSpeed = 0.3;									// 0 means instant button fill
	bool Enabled = true;										// Allows user to click
	bool MultiChoice = false;
	float ButtonsScaleX = 0.2;									// ButtonScaleX means how much size buttons will take
	float ButtonSizeScale = 0.65;								// ButtonSizeScale means how big button will be, where 1 is maximum button size by current ButtonsScaleX
	float MultiChoiceRoundness = 0.3;
	bool AnchorToLeft = true;									// true means anchoring items to left side | false means anchoring items to right side
	bool RoundTexture = false;									// true means crop part of text which falls aside from the background border
	Animate::Function AnimationFunction = Animate::Linear;
	Animate::Ease AnimationEase = Animate::In;
	MouseButtonType ButtonType = MOUSE_LEFT;	// Which button will toggle switcher

	int AddItem(const std::string& Text, CheckBoxItemVisual Visual);
	void RemoveItem(int id);
	void ChangeVisual(int id, CheckBoxItemVisual visual);
	void ChangeText(int id, const std::string& text);
	void ChangeFontFace(int id, const std::string& font);
	void ChangeTextColor(int id, SIMPLEUI_CORE::Color color);
	bool GetValue(int id);
	void SetValue(int id, bool value);
	void OnToggle(std::function<void(Instance*, int, bool)> f);
	void Draw() override;
	void Update(bool posOrSizeChanged) override;
	CheckBox* Clone() const override;
	static CheckBox* New(Instance* parent = nullptr);
};