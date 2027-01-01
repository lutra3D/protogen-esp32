#include "P3MatrixFaceDisplay.hpp"

P3MatrixFaceDisplay::P3MatrixFaceDisplay(int panelResX, int panelResY, int panelChainLength)
    : AnimationFaceDisplay(panelResX * panelChainLength, panelResY),
      display_(nullptr),
      colorBlue_(0),
      colorBlack_(0),
      panelResX_(panelResX),
      panelResY_(panelResY),
      panelChainLength_(panelChainLength)
{
}

P3MatrixFaceDisplay::~P3MatrixFaceDisplay()
{

    if (display_ != nullptr)
    {
        delete display_;
        display_ = nullptr;
    }
}

bool P3MatrixFaceDisplay::displayReady() const
{
    return display_ != nullptr;
}

bool P3MatrixFaceDisplay::begin()
{
    Serial.println("[I] Initializing P3MatrixFaceDisplay...");
    HUB75_I2S_CFG mxconfig(panelResX_, panelResY_, panelChainLength_);
    mxconfig.gpio.e = addressEPin;
    mxconfig.clkphase = false;

    display_ = new MatrixPanel_I2S_DMA(mxconfig);
    display_->begin();

    initializeColors();

    display_->fillScreen(colorBlack_);
    display_->setCursor(5, 0);
    display_->setTextColor(colorBlue_);
    display_->setTextSize(1);
    display_->println("ProtoFW 2.0");
    display_->setCursor(12, 10);
    display_->println("Lutra 3D");

    return true;
}

void P3MatrixFaceDisplay::drawPixel(int x, int y, Color color)
{
    display_->drawPixel(x, y, display_->color565(color.getRed(), color.getGreen(), color.getBlue()));
}

void P3MatrixFaceDisplay::initializeColors()
{
    colorBlue_ = display_->color565(0, 0, 255);
    colorBlack_ = display_->color565(0, 0, 0);
}
