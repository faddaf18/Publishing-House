#pragma once

#include <memory>
#include <utility>

// Create a Qt object under RAII, then transfer ownership to its QObject parent.
// Qt destroys the object automatically when the parent is destroyed.
template <typename ObjectType, typename ParentType, typename... Args>
ObjectType* makeQtOwned(ParentType* parent, Args&&... args) {
    auto object = std::make_unique<ObjectType>(std::forward<Args>(args)..., parent);
    return object.release();
}
