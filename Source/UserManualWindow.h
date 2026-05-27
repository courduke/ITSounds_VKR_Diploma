#pragma once
#include <JuceHeader.h>
#include "ITSoundsLookAndFeel.h"



class UserManualWindow : public juce::Component
{
public:
    
    struct PageData
    {
        const char* navLabel;
        const char* body;
    };

    static constexpr int NUM_PAGES = 4;


    static const PageData& getPage(int idx)
    {
        static const PageData pages[NUM_PAGES] =
        {

            {
                u8"8-Band EQ",

                u8"8-BAND EQUALIZER\n"
                u8"=================\n"
                u8"\n"
                u8"ЧТО ЭТО?\n"
                u8"Параметрический эквалайзер с 8 независимыми полосами.\n"
                u8"Каждая полоса усиливает или ослабляет выбранную область\n"
                u8"частотного спектра. Анализатор спектра на фоне графика\n"
                u8"показывает частотный состав воспроизводимого аудио\n"
                u8"в реальном времени.\n"
                u8"\n"
                u8"ТИПЫ ФИЛЬТРОВ\n"
                u8"  HP  (High-Pass)   — срезает все частоты НИЖЕ среза.\n"
                u8"                      Применяй на 60-120 Гц для удаления гула\n"
                u8"  LS  (Low-Shelf)   — равномерный подъём/спад низких частот\n"
                u8"  PK  (Peak)        — локальный «горб» или «яма» по частоте.\n"
                u8"                      Основной инструмент точечной коррекции\n"
                u8"  HS  (High-Shelf)  — равномерный подъём/спад высоких частот\n"
                u8"  LP  (Low-Pass)    — срезает все частоты ВЫШЕ среза\n"
                u8"\n"
                u8"УПРАВЛЕНИЕ\n"
                u8"  ON / --         — включение полосы (кнопка слева от типа)\n"
                u8"  Тип (HP/LS/...) — клик меняет тип фильтра по кругу\n"
                u8"  Freq            — двойной клик → ввод вручную (20–20 000 Гц)\n"
                u8"  Gain (слайдер вверх/вниз) — подъём / спад ±12 дБ\n"
                u8"  Q   (слайдер влево/вправо) — ширина полосы (только для PK):\n"
                u8"      низкий Q  → широкое, «красящее» изменение тембра\n"
                u8"      высокий Q → узкое, хирургическое исправление\n"
                u8"\n"
                u8"СОВЕТЫ ПО ЗВУКУ\n"
                u8"  Вокал:\n"
                u8"    HP 80-100 Гц       — убирает гул и вибрацию микрофона\n"
                u8"    PK +2 дБ / 200 Гц  — добавляет «телесность» голоса\n"
                u8"    PK +3 дБ / 3-5 кГц — присутствие и разборчивость\n"
                u8"    HS +1.5 дБ / 12 кГц — воздух и блеск\n"
                u8"\n"
                u8"  Бас-гитара:\n"
                u8"    HP 30-40 Гц        — гул помещения\n"
                u8"    LS +3 дБ / 60 Гц   — телесность и основной тон\n"
                u8"    PK -3 дБ / 400 Гц  — убрать бочкообразность\n"
                u8"\n"
                u8"  Общий принцип: срезы (спад) всегда звучат натуральнее\n"
                u8"  подъёмов. Ориентируйтесь на анализатор спектра: если\n"
                u8"  полоса «перегружена» — попробуйте срез, а не подъём\n"
                u8"  соседних.\n"
            },

            {
                u8"VCA Compressor",

                u8"VCA COMPRESSOR\n"
                u8"===============\n"
                u8"\n"
                u8"ЧТО ЭТО?\n"
                u8"Динамический обработчик, который автоматически снижает\n"
                u8"громкость сигнала при превышении порога (Threshold).\n"
                u8"Результат — более ровный и плотный звук.\n"
                u8"\n"
                u8"ПАРАМЕТРЫ\n"
                u8"  Threshold  — уровень срабатывания (дБ). Чем ниже значение,\n"
                u8"               тем больше сигнала попадает под компрессию\n"
                u8"\n"
                u8"  Ratio      — степень сжатия. Например, 4:1 означает:\n"
                u8"               за каждые 4 дБ выше порога на выход идёт 1 дБ.\n"
                u8"               Значение 1:1 = компрессии нет; 20:1+ ≈ лимитер\n"
                u8"\n"
                u8"  Attack     — время (мс) реакции на превышение порога.\n"
                u8"               Быстрый (1-5 мс)   — убирает пики, «срезает» удар\n"
                u8"               Медленный (20-50 мс) — сохраняет атаку инструмента\n"
                u8"\n"
                u8"  Release    — время (мс) возврата к исходному усилению.\n"
                u8"               Слишком короткое → «помпование» (слышимый ритм)\n"
                u8"               Слишком длинное  → компрессор не успевает отпустить\n"
                u8"\n"
                u8"  Makeup     — компенсирующий подъём (дБ) после сжатия.\n"
                u8"               Настраивай так, чтобы субъективная громкость\n"
                u8"               с компрессором совпадала с громкостью без него\n"
                u8"\n"
                u8"  RMS / PEAK — режим детектора:\n"
                u8"               RMS  = усредняет сигнал → мягко, музыкально\n"
                u8"               PEAK = реагирует на пики мгновенно → жёстко, точно\n"
                u8"\n"
                u8"СОВЕТЫ ПО ЗВУКУ\n"
                u8"  Плотный вокал:\n"
                u8"    Threshold -18 дБ, Ratio 3:1–4:1, Attack 15-30 мс,\n"
                u8"    Release 60-100 мс, Makeup +4..+6 дБ, режим RMS\n"
                u8"\n"
                u8"  Ударные (панч без потери атаки):\n"
                u8"    Threshold -12 дБ, Ratio 6:1–8:1, Attack 1-5 мс,\n"
                u8"    Release 40-80 мс, режим PEAK\n"
                u8"\n"
                u8"  Мастер-шина (лёгкая склейка микса):\n"
                u8"    Ratio 1.5:1–2:1, Threshold -4...-2 дБ, медленный Attack,\n"
                u8"    средний Release, режим RMS\n"
                u8"\n"
                u8"  Проверка результата: используй «Bypass All Effects» в меню\n"
                u8"  Effects — сравни A/B при одинаковой воспринимаемой громкости.\n"
                u8"  Если с компрессором звучит лучше — настройка верна.\n"
            },

            {
                u8"Optical Comp",

                u8"OPTICAL COMPRESSOR  (LA-2A Style)\n"
                u8"===================================\n"
                u8"\n"
                u8"ЧТО ЭТО?\n"
                u8"Оптический компрессор с мягким, «музыкальным» характером,\n"
                u8"инспирированный легендарным аппаратным LA-2A. В отличие от\n"
                u8"VCA-компрессора, оптический элемент реагирует нелинейно:\n"
                u8"медленнее на громкие сигналы и быстрее на тихие — это создаёт\n"
                u8"органичный, «живой» результат обработки.\n"
                u8"\n"
                u8"ПАРАМЕТРЫ\n"
                u8"  Input          — входное усиление (0–100%).\n"
                u8"                   Чем выше Input, тем сильнее «нагружается»\n"
                u8"                   оптический элемент и тем заметнее компрессия\n"
                u8"\n"
                u8"  Peak Reduction — глубина ограничения пиков (0–100%).\n"
                u8"                   Аналог совмещённых Threshold и Ratio в одном\n"
                u8"                   регуляторе: выше значение → сильнее сжатие\n"
                u8"\n"
                u8"GR-МЕТР\n"
                u8"  Зелёная полоса показывает текущее снижение усиления (GR, дБ).\n"
                u8"  При правильной настройке метр должен едва двигаться на\n"
                u8"  тихих моментах и заметно — на акцентах. Рабочая точка:\n"
                u8"  3–6 дБ GR на пиках.\n"
                u8"\n"
                u8"СОВЕТЫ ПО ЗВУКУ\n"
                u8"  Вокал:\n"
                u8"    Input 55-65%, Peak Reduction 35-45%.\n"
                u8"    Мягкое «склеивание» фраз без слышимых артефактов атаки\n"
                u8"\n"
                u8"  Бас (электрический / синтезированный):\n"
                u8"    Input 65-75%, Peak Reduction 45-55%.\n"
                u8"    Убирает динамические неровности, даёт монолитный тон\n"
                u8"\n"
                u8"  Мастер-шина:\n"
                u8"    Input 30-40%, Peak Reduction 20-30%.\n"
                u8"    Склеивает элементы микса, добавляет объём без заметного\n"
                u8"    характера сжатия\n"
                u8"\n"
                u8"  Как найти рабочую точку:\n"
                u8"    Поднимай Input до момента, когда GR-метр начинает двигаться\n"
                u8"    при каждом акценте — это идеальное положение оптического\n"
                u8"    элемента. Затем подбери Peak Reduction по вкусу.\n"
            },

            {
                u8"Reverb",

                u8"REVERB  (РЕВЕРБЕРАЦИЯ)\n"
                u8"=======================\n"
                u8"\n"
                u8"ЧТО ЭТО?\n"
                u8"Эффект, имитирующий акустику реального помещения: звук\n"
                u8"отражается от стен и постепенно затухает, создавая ощущение\n"
                u8"глубины и пространства вокруг источника.\n"
                u8"\n"
                u8"ПАРАМЕТРЫ\n"
                u8"  Decay      — время затухания хвоста реверберации (0–1):\n"
                u8"               0.2-0.4 = тесная комната\n"
                u8"               0.5-0.7 = студийная комната / малый зал\n"
                u8"               0.8-1.0 = концертный зал или собор\n"
                u8"\n"
                u8"  Pre-delay  — задержка до начала реверберации (0–200 мс).\n"
                u8"               Создаёт «воздух» между прямым звуком и\n"
                u8"               первыми отражениями. Больше — дальше «стены»\n"
                u8"\n"
                u8"  Width      — стереоширина хвоста (0–1).\n"
                u8"               1.0 = максимальный стереообраз пространства\n"
                u8"\n"
                u8"  Mix        — баланс сухого (dry) и обработанного (wet) сигнала:\n"
                u8"               0.10–0.20 = лёгкое ощущение пространства\n"
                u8"               0.25–0.40 = заметная комната или зал\n"
                u8"               0.50+     = погружение, выраженный эффект\n"
                u8"               1.0       = только обработанный сигнал\n"
                u8"\n"
                u8"  Damping    — затухание высоких частот в хвосте (0–1):\n"
                u8"               низкий (0.1–0.3)  = яркий, стеклянный хвост\n"
                u8"               средний (0.4–0.6) = натуральная комната\n"
                u8"               высокий (0.7–1.0) = тёплый, «деревянный» хвост\n"
                u8"\n"
                u8"СОВЕТЫ ПО ЗВУКУ\n"
                u8"  Студийный вокал:\n"
                u8"    Decay 0.45, Pre-delay 22 мс, Width 0.8,\n"
                u8"    Mix 0.18, Damping 0.55\n"
                u8"\n"
                u8"  Концертный зал (инструменты):\n"
                u8"    Decay 0.80, Pre-delay 55 мс, Width 1.0,\n"
                u8"    Mix 0.28, Damping 0.25\n"
                u8"\n"
                u8"  Пружинная реверберация (ретро-гитара):\n"
                u8"    Decay 0.35, Pre-delay 8 мс, Width 0.5,\n"
                u8"    Mix 0.32, Damping 0.75\n"
                u8"\n"
                u8"  Приём с Pre-delay:\n"
                u8"    Pre-delay 30-40 мс выдвигает вокал вперёд относительно\n"
                u8"    реверберации: голос остаётся «сухим и близким», а хвост\n"
                u8"    добавляет глубину позади — профессиональный приём\n"
                u8"    в поп- и рок-продакшене.\n"
            }
        };

        return pages[juce::jlimit(0, NUM_PAGES - 1, idx)];
    }

    UserManualWindow()
    {

        juce::TextButton* navBtns[] = { &btnEQ, &btnVCA, &btnOpt, &btnReverb };
        for (int i = 0; i < NUM_PAGES; ++i)
        {

            navBtns[i]->setButtonText(
                juce::String::fromUTF8(getPage(i).navLabel));
            navBtns[i]->setColour(juce::TextButton::buttonColourId,  Colors::bg3);
            navBtns[i]->setColour(juce::TextButton::textColourOffId, Colors::text2);
            navBtns[i]->onClick = [this, i] { selectPage(i); };
            addAndMakeVisible(*navBtns[i]);
        }

        content.setMultiLine(true);
        content.setReadOnly(true);
        content.setScrollbarsShown(true);
        content.setPopupMenuEnabled(false);
        content.setColour(juce::TextEditor::backgroundColourId, Colors::bg0);
        content.setColour(juce::TextEditor::textColourId,       Colors::text1);
        content.setColour(juce::TextEditor::outlineColourId,    Colors::border);
        content.setColour(juce::TextEditor::shadowColourId,
                          juce::Colours::transparentBlack);
        content.setColour(juce::ScrollBar::thumbColourId, Colors::bg4);
        addAndMakeVisible(content);

        selectPage(0);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bg1);

        g.setColour(Colors::bg2);
        g.fillRect(0, 0, SIDEBAR_W, getHeight());
        g.setColour(Colors::border);
        g.drawLine((float)SIDEBAR_W, 0.f, (float)SIDEBAR_W, (float)getHeight(), 1.f);

        g.setColour(Colors::bg4);
        g.fillRect(0, 0, SIDEBAR_W, HDR_H);
        g.setFont(juce::Font(juce::FontOptions(
            ITSoundsLookAndFeel::APP_FONT_NAME, 13.f, juce::Font::bold)));
        g.setColour(Colors::accent2);
        g.drawText("USER MANUAL", 0, 0, SIDEBAR_W, HDR_H,
                   juce::Justification::centred);
        g.setColour(Colors::border);
        g.drawLine(0.f, (float)HDR_H, (float)SIDEBAR_W, (float)HDR_H, 1.f);
    }

    void resized() override
    {
        juce::TextButton* navBtns[] = { &btnEQ, &btnVCA, &btnOpt, &btnReverb };
        int y = HDR_H + PAD;
        for (int i = 0; i < NUM_PAGES; ++i)
        {
            navBtns[i]->setBounds(PAD, y, SIDEBAR_W - PAD * 2, BTN_H);
            y += BTN_H + 6;
        }
        content.setBounds(SIDEBAR_W + PAD, PAD,
                          getWidth()  - SIDEBAR_W - PAD * 2,
                          getHeight() - PAD * 2);
    }

    static void show()
    {
        auto* win = new UserManualWindow();
        win->setSize(780, 520);

        juce::DialogWindow::LaunchOptions opts;
        opts.content.setOwned(win);
        opts.dialogTitle                  = "User Manual";
        opts.dialogBackgroundColour       = Colors::bg1;
        opts.escapeKeyTriggersCloseButton = true;
        opts.useNativeTitleBar            = false;
        opts.resizable                    = true;
        opts.launchAsync();
    }

private:
    static const int SIDEBAR_W = 154;
    static const int HDR_H     = 36;
    static const int BTN_H     = 42;
    static const int PAD       = 8;

    juce::TextButton btnEQ    {};
    juce::TextButton btnVCA   {};
    juce::TextButton btnOpt   {};
    juce::TextButton btnReverb{};
    juce::TextEditor content  {"manual_content"};

    int selectedPage = -1;

    void selectPage(int page)
    {
        if (page == selectedPage) return;
        selectedPage = page;

        juce::TextButton* navBtns[] = { &btnEQ, &btnVCA, &btnOpt, &btnReverb };
        for (int i = 0; i < NUM_PAGES; ++i)
        {
            bool active = (i == page);
            navBtns[i]->setColour(juce::TextButton::buttonColourId,
                                  active ? Colors::bg4 : Colors::bg3);
            navBtns[i]->setColour(juce::TextButton::textColourOffId,
                                  active ? Colors::accent2 : Colors::text2);
            navBtns[i]->repaint();
        }

        content.setFont(juce::Font(juce::FontOptions(
            ITSoundsLookAndFeel::APP_FONT_NAME, 15.f, juce::Font::plain)));
        content.setText(
            juce::String::fromUTF8(getPage(page).body),
            false);
        content.setCaretPosition(0);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UserManualWindow)
};
