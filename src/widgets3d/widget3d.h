//
// Created by thisdp 2025/10/15.
// 3D Widget Base for EOGS
//

#pragma once

#include <Arduino.h>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <functional>
#include <map>
#include "../event/event.h"
#include "../EOGS_hal/EOGS_hal.h"
#include "../widgets/widget.h"

// 前向声明
class EOGS;
class EOGSAnimBase;
class EOGSEventListener;
class EOGSEvent;

// 3D控件类基类
class EOGSWidget3DBase {
protected:
    static uint32_t nextId;  // 用于生成Widget3D对象的唯一ID
    uint32_t id;  // 对象的唯一ID
    EOGSWidget3DBase* parent;  // 父级元素指针
    
    // 基本坐标数据
    float x, y, z;  // 位置坐标
    float rx, ry, rz;  // 旋转角度（弧度）

public:
    EOGSWidget3DBase(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f, 
                    float _rx = 0.0f, float _ry = 0.0f, float _rz = 0.0f)
        : id(nextId++), parent(nullptr),
        x(_x), y(_y), z(_z), rx(_rx), ry(_ry), rz(_rz) {}

    virtual ~EOGSWidget3DBase();
    
    // 新Class需要重载的
public:
    // 事件系统
    EOGSEventListener* on(const EOGSEventID event, std::function<void(EOGSEvent*)> callback, bool receivePropagate = true, int priority = 0);
    void triggerEvent(EOGSEvent* event, EOGSEventPropagate propagationMode = EOGSEventPropagate::None);
    void off(const EOGSEventID event);
    void off(const EOGSEventID event, EOGSEventListener* listener);
    void off();
    
    // 纯虚函数接口
    virtual void render3D(EOGS* eogs) = 0;
    virtual bool isContainer() const { return false; };
    virtual std::vector<EOGSWidget3DBase*>* getChildren() { return nullptr; }
    
    // Getter方法
    float getX() const { return x; }
    float getY() const { return y; }
    float getZ() const { return z; }
    float getRotationX() const { return rx; }
    float getRotationY() const { return ry; }
    float getRotationZ() const { return rz; }
    virtual EOGSWidget3DBase* getParent() const { return parent; }
    virtual EOGS* getEOGS() { return parent != nullptr ? parent->getEOGS() : nullptr; }
    
    // Setter方法
    void setPosition(float _x, float _y, float _z);
    void setX(float _x);
    void setY(float _y);
    void setZ(float _z);
    void setRotation(float _rx, float _ry, float _rz);
    void setRotationX(float _rx);
    void setRotationY(float _ry);
    void setRotationZ(float _rz);
    void setParent(EOGSWidget3DBase* _parent, bool isUpdateChild = true);
    void addChild(EOGSWidget3DBase* child, bool isUpdateParent = true);
    void removeChild(EOGSWidget3DBase* child, bool isUpdateParent = true);

    // 新Class可能需要重载的
protected:
    virtual void renderChildren(EOGS* eogs) {
        std::vector<EOGSWidget3DBase*>* children = getChildren();
        if(children == nullptr) return;
        for (auto child : *children){
            if(child == nullptr) continue;
            child->render3D(eogs);
        }
    }

    // 结束
public:
    // 模板方法，用于创建任何类型的Widget3D
    template<typename WidgetType, typename... Args>
    [[nodiscard]] WidgetType* create(Args&&... args) {
        static_assert(std::is_base_of<EOGSWidget3DBase, WidgetType>::value, "WidgetType must derive from EOGSWidget3DBase");
        WidgetType* newWidget = new WidgetType(std::forward<Args>(args)...);
        if(newWidget != nullptr && isContainer()) addChild(newWidget);
        return newWidget;
    }
    
    template<typename AnimType, typename... Args>
    [[nodiscard]] AnimType* createAnim(Args&&... args) {
        static_assert(std::is_base_of<EOGSAnimBase, AnimType>::value, "AnimType must be a valid animation type");
        AnimType* newAnim = new AnimType(static_cast<EOGSWidget3DBase*>(this), std::forward<Args>(args)...);
        if (newAnim != nullptr) addAnimToEOGS(newAnim);
        return newAnim;
    }
    
private:
    // 辅助函数，用于将动画添加到EOGS实例中
    void addAnimToEOGS(void* anim);
};

// 3D控件类模板（使用CRTP实现链式调用的协变返回）
template<typename Derived>
class EOGSWidget3D : public EOGSWidget3DBase {
public:
    EOGSWidget3D(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f, 
                float _rx = 0.0f, float _ry = 0.0f, float _rz = 0.0f) 
        : EOGSWidget3DBase(_x, _y, _z, _rx, _ry, _rz) {}
    
    virtual Derived* addChild(EOGSWidget3DBase* child, bool isUpdateParent = true) { 
        EOGSWidget3DBase::addChild(child, isUpdateParent); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* removeChild(EOGSWidget3DBase* child, bool isUpdateParent = true) { 
        EOGSWidget3DBase::removeChild(child, isUpdateParent); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setPosition(float _x, float _y, float _z) { 
        EOGSWidget3DBase::setPosition(_x, _y, _z); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setX(float _x) { 
        EOGSWidget3DBase::setX(_x); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setY(float _y) { 
        EOGSWidget3DBase::setY(_y); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setZ(float _z) { 
        EOGSWidget3DBase::setZ(_z); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setRotation(float _rx, float _ry, float _rz) { 
        EOGSWidget3DBase::setRotation(_rx, _ry, _rz); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setRotationX(float _rx) { 
        EOGSWidget3DBase::setRotationX(_rx); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setRotationY(float _ry) { 
        EOGSWidget3DBase::setRotationY(_ry); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setRotationZ(float _rz) { 
        EOGSWidget3DBase::setRotationZ(_rz); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* setParent(EOGSWidget3DBase* _parent, bool isUpdateChild = true) { 
        EOGSWidget3DBase::setParent(_parent, isUpdateChild); 
        return static_cast<Derived*>(this); 
    }
    // Chainable event API wrappers (covariant return type)
    virtual Derived* triggerEvent(EOGSEvent* event, EOGSEventPropagate propagationMode = EOGSEventPropagate::None) { 
        EOGSWidget3DBase::triggerEvent(event, propagationMode); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* triggerEvent(EOGSEvent &event, EOGSEventPropagate propagationMode = EOGSEventPropagate::None) { 
        EOGSWidget3DBase::triggerEvent(&event, propagationMode); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* off(const EOGSEventID event) { 
        EOGSWidget3DBase::off(event); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* off(const EOGSEventID event, EOGSEventListener* listener) { 
        EOGSWidget3DBase::off(event, listener); 
        return static_cast<Derived*>(this); 
    }
    virtual Derived* off() { 
        EOGSWidget3DBase::off(); 
        return static_cast<Derived*>(this); 
    }
    
    // 静态方法包装，用于动态事件ID分配
    static EOGSEventID requestEventID() { return EOGSEvent::requestEventID(); }
};