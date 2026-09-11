#include "screen3d.h"

// 构造函数
EOGSScreen3D::EOGSScreen3D(float _x, float _y, float _z, float _rx, float _ry, float _rz)
    : EOGSWidget3D<EOGSScreen3D>(_x, _y, _z, _rx, _ry, _rz) {}

// 析构函数
EOGSScreen3D::~EOGSScreen3D() {
    std::vector<EOGSWidget3DBase*>* children = getChildren();
    for (EOGSWidget3DBase* child : *children) {
        if (child) delete child;
    }
    children->clear();
}

EOGS* EOGSScreen3D::getEOGS() { return eogs; }
void EOGSScreen3D::setEOGS(EOGS* _eogs) { eogs = _eogs; }

// 容器实现
bool EOGSScreen3D::isContainer() const { return true; }
std::vector<EOGSWidget3DBase*>* EOGSScreen3D::getChildren() { return &children; }
void EOGSScreen3D::render3D(EOGS* eogs) { 
    renderChildren(eogs); 
}