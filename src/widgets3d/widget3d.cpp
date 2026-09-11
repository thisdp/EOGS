#include "widget3d.h"

// 静态成员初始化
uint32_t EOGSWidget3DBase::nextId = 1;

// 析构函数
EOGSWidget3DBase::~EOGSWidget3DBase() {
    // 清理事件监听器
    off();
}

// 事件系统实现
EOGSEventListener* EOGSWidget3DBase::on(const EOGSEventID event, std::function<void(EOGSEvent*)> callback, bool receivePropagate, int priority) {
    // 这里需要实现事件监听器注册逻辑
    // 暂时返回nullptr，具体实现需要参考EOGSWidgetBase的实现
    return nullptr;
}

void EOGSWidget3DBase::triggerEvent(EOGSEvent* event, EOGSEventPropagate propagationMode) {
    // 这里需要实现事件触发逻辑
    // 暂时留空，具体实现需要参考EOGSWidgetBase的实现
}

void EOGSWidget3DBase::off(const EOGSEventID event) {
    // 这里需要实现移除特定事件的所有监听器逻辑
    // 暂时留空，具体实现需要参考EOGSWidgetBase的实现
}

void EOGSWidget3DBase::off(const EOGSEventID event, EOGSEventListener* listener) {
    // 这里需要实现移除特定事件的指定监听器逻辑
    // 暂时留空，具体实现需要参考EOGSWidgetBase的实现
}

void EOGSWidget3DBase::off() {
    // 这里需要实现移除this对象的所有监听器逻辑
    // 暂时留空，具体实现需要参考EOGSWidgetBase的实现
}

// Setter方法实现
void EOGSWidget3DBase::setPosition(float _x, float _y, float _z) {
    x = _x;
    y = _y;
    z = _z;
}

void EOGSWidget3DBase::setX(float _x) {
    x = _x;
}

void EOGSWidget3DBase::setY(float _y) {
    y = _y;
}

void EOGSWidget3DBase::setZ(float _z) {
    z = _z;
}

void EOGSWidget3DBase::setRotation(float _rx, float _ry, float _rz) {
    rx = _rx;
    ry = _ry;
    rz = _rz;
}

void EOGSWidget3DBase::setRotationX(float _rx) {
    rx = _rx;
}

void EOGSWidget3DBase::setRotationY(float _ry) {
    ry = _ry;
}

void EOGSWidget3DBase::setRotationZ(float _rz) {
    rz = _rz;
}

void EOGSWidget3DBase::setParent(EOGSWidget3DBase* _parent, bool isUpdateChild) {
    parent = _parent;
}

void EOGSWidget3DBase::addChild(EOGSWidget3DBase* child, bool isUpdateParent) {
    if (child == nullptr) return;
    
    // 只有容器才能添加子元素
    if (!isContainer()) return;
    
    std::vector<EOGSWidget3DBase*>* children = getChildren();
    if (children != nullptr) {
        child->setParent(this, isUpdateParent);
        children->push_back(child);
    }
}

void EOGSWidget3DBase::removeChild(EOGSWidget3DBase* child, bool isUpdateParent) {
    if (child == nullptr) return;
    
    std::vector<EOGSWidget3DBase*>* children = getChildren();
    if (children != nullptr) {
        auto it = std::find(children->begin(), children->end(), child);
        if (it != children->end()) {
            children->erase(it);
            if (isUpdateParent) {
                child->setParent(nullptr, false);
            }
        }
    }
}

// 辅助函数实现
void EOGSWidget3DBase::addAnimToEOGS(void* anim) {
    // 这里需要实现将动画添加到EOGS实例的逻辑
    // 暂时留空，具体实现需要参考EOGSWidgetBase的实现
}