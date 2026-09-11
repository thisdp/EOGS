//
// Created by thisdp 2025/10/15.
// 3D Screen for EOGS
//
#pragma once

#include "widget3d.h"
#include <vector>

// 3D屏幕，使用3D坐标系统
class EOGSScreen3D : public EOGSWidget3D<EOGSScreen3D> {
//构造析构
public:
    EOGSScreen3D(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f, 
                float _rx = 0.0f, float _ry = 0.0f, float _rz = 0.0f);
    ~EOGSScreen3D();
    EOGS *getEOGS();
    void setEOGS(EOGS *_eogs);
private:
    EOGS *eogs;
//容器实现
protected:
    std::vector<EOGSWidget3DBase*> children;  // 子级元素列表
public:
    bool isContainer() const override;
    std::vector<EOGSWidget3DBase*>* getChildren() override;
    void render3D(EOGS* eogs) override;
};