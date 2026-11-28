//
// EOGS 示例：Chart + Layout + Focus
//
// 演示三件新东西：
//   1) EOGSChart    —— 双曲线折线图（温度 + 目标），自动量程
//   2) EOGSRow      —— 顶部/底部按钮行，等分 + 间距 + 内边距，不再手算坐标
//   3) EOGSFocusManager —— 按键切换焦点、Confirm 事件、自动画焦点框
//
// 接线（按你的板子改）：
//   OLED  I2C SDA/SCL 用板子默认引脚
//   按键  NEXT=IO4  PREV=IO5  OK=IO6，另一端接 GND（内部上拉，低电平有效）
//
#include <Arduino.h>
#include <U8g2lib.h>

#include <EOGS.h>
#include <EOGS_U8G2_HAL.h>
#include <widgets/chart.h>
#include <widgets/layout.h>
#include <widgets/label.h>
#include <input/focus.h>

// ---------------- 按键 ----------------
constexpr uint8_t PIN_NEXT = 4;
constexpr uint8_t PIN_PREV = 5;
constexpr uint8_t PIN_OK   = 6;

// ---------------- 屏幕 / EOGS ----------------
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE);
U8G2_EOGS_HAL hal(u8g2);
EOGS eogs(hal, 128, 64, 30);          // 30 FPS 上限

// ---------------- 控件 ----------------
EOGSRow*    rowTop;
EOGSRow*    rowBottom;
EOGSChart*  chart;
EOGSLabel*  lblTemp;
EOGSLabel*  lblPwr;
EOGSLabel*  lblMode;
EOGSLabel*  lblA;
EOGSLabel*  lblB;
EOGSLabel*  lblC;

// ---------------- 输入 / 焦点 ----------------
EOGSDigitalButton keyNext(hal);
EOGSDigitalButton keyPrev(hal);
EOGSDigitalButton keyOk(hal);
EOGSFocusManager  focus(eogs);        // 自动接管 postRender 画焦点框

uint32_t lastSample = 0;
uint32_t lastSecond = 0;
float    phase = 0.0f;

void setup() {
    Serial.begin(115200);

    pinMode(PIN_NEXT, INPUT_PULLUP);
    pinMode(PIN_PREV, INPUT_PULLUP);
    pinMode(PIN_OK,   INPUT_PULLUP);

    u8g2.begin();
    u8g2.setContrast(180);

    // ---- 顶部一行三个数值（等分，间距 4，内边距 1）----
    rowTop = eogs.create<EOGSRow>(0, 0, 128, 12, false, 1, 4);
    lblTemp = rowTop->create<EOGSLabel>(0, 0, 0, 0);
    lblPwr  = rowTop->create<EOGSLabel>(0, 0, 0, 0);
    lblMode = rowTop->create<EOGSLabel>(0, 0, 0, 0);
    lblTemp->setText("T --")->setHAlign(HAlign::CENTER)->setVAlign(VAlign::CENTER);
    lblPwr ->setText("P --")->setHAlign(HAlign::CENTER)->setVAlign(VAlign::CENTER);
    lblMode->setText("IDLE")->setHAlign(HAlign::CENTER)->setVAlign(VAlign::CENTER);

    // ---- 中间图表：两条曲线 ----
    chart = eogs.create<EOGSChart>(0, 12, 128, 38, false, 64);
    chart->addSeries(DrawColor::WHITE);   // 0 = 实测
    chart->addSeries(DrawColor::WHITE);   // 1 = 目标
    chart->setGrid(true)->setBorder(true);

    // ---- 底部一行三个可聚焦按钮 ----
    rowBottom = eogs.create<EOGSRow>(0, 50, 128, 14, false, 2, 6);
    lblA = rowBottom->create<EOGSLabel>(0, 0, 0, 0);
    lblB = rowBottom->create<EOGSLabel>(0, 0, 0, 0);
    lblC = rowBottom->create<EOGSLabel>(0, 0, 0, 0);
    lblA->setText("[ A ]")->setHAlign(HAlign::CENTER)->setVAlign(VAlign::CENTER);
    lblB->setText("[ B ]")->setHAlign(HAlign::CENTER)->setVAlign(VAlign::CENTER);
    lblC->setText("[ C ]")->setHAlign(HAlign::CENTER)->setVAlign(VAlign::CENTER);

    // ---- 焦点 + 按键 ----
    focus.add(lblA)->add(lblB)->add(lblC);
    focus.setRing(true);          // 标签没有自带选中态，用外框表示焦点
    focus.bindKeys(keyNext, keyPrev, keyOk);
    focus.onActivate([](EOGSWidgetBase* w, int16_t idx) {
        // Confirm 事件回调：这里简单地把被选中的标签改一下文本
        auto* lbl = static_cast<EOGSLabel*>(w);
        lbl->setText(idx == 0 ? "[ A*]" : (idx == 1 ? "[ B*]" : "[ C*]"));
        Serial.printf("activate #%d\n", idx);
    });
}

void loop() {
    // 1) 喂按键状态（低电平有效）
    keyNext.update(!digitalRead(PIN_NEXT));
    keyPrev.update(!digitalRead(PIN_PREV));
    keyOk.update(!digitalRead(PIN_OK));

    // 2) 每 100 ms 采一个点：实测温度走正弦，目标恒为 30
    const uint32_t now = millis();
    if (now - lastSample >= 100) {
        lastSample = now;
        phase += 0.12f;
        const float temp = 28.0f + 6.0f * sinf(phase);
        chart->push(0, temp);
        chart->push(1, 30.0f);

        char buf[24];
        snprintf(buf, sizeof(buf), "T %.1f", temp);
        lblTemp->setText(buf);
        snprintf(buf, sizeof(buf), "P %dW", 120 + (int)(temp * 2));
        lblPwr->setText(buf);
    }

    // 3) 每秒刷一次运行状态
    if (now - lastSecond >= 1000) {
        lastSecond = now;
        lblMode->setText(focus.getIndex() == 0 ? "RUN" : "SET");
    }

    // 4) 渲染
    eogs.render();
}
