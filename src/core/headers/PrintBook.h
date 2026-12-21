#pragma once
#include "core/headers/Publication.h"

enum class CoverType { Soft, Hard };

struct PrintBookData {
    int id = 0;
    std::string title;
    std::string genre;
    int year = 0;
    int authorId = 0;
    int pageCount = 0;
    CoverType coverType = CoverType::Soft;
    int printRun = 0;
};

inline const char* toString(CoverType c) {
    return c == CoverType::Hard ? "Твёрдая" : "Мягкая";
}

class PrintBook : public Publication {
    int pageCount_;
    CoverType coverType_;
    int printRun_;
protected:
    void write(std::ostream& os) const override;
    void read(std::istream& is) override;
public:
    explicit PrintBook(PrintBookData data);

    int getPageCount() const { return pageCount_; }
    CoverType getCoverType() const { return coverType_; }
    int getPrintRun() const { return printRun_; }
    void setPrintRun(int printRun);
    void setPageCount(int pageCount) { pageCount_ = pageCount; }
    void setCoverType(CoverType coverType) { coverType_ = coverType; }

    double calculateCost() const override;
    int productionDays() const override;
    std::string typeName() const override { return "PrintBook"; }
};
