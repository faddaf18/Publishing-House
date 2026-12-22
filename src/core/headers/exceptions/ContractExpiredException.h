#pragma once

#include "PublishingException.h"
#include <format>

class ContractExpiredException : public PublishingException {
    int contractId_;
public:
    explicit ContractExpiredException(int contractId)
        : PublishingException(std::format("Срок действия договора №{} истёк", contractId),
                              "ContractExpiredException"),
          contractId_(contractId) {}
    int contractId() const { return contractId_; }
};
