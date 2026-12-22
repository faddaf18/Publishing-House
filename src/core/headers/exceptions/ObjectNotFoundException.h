#pragma once

#include "PublishingException.h"
#include <format>

class ObjectNotFoundException : public PublishingException {
    int objectId_;
public:
    explicit ObjectNotFoundException(int objectId)
        : PublishingException(std::format("Объект с id = {} не найден", objectId),
                              "ObjectNotFoundException"),
          objectId_(objectId) {}
    int objectId() const { return objectId_; }
};
