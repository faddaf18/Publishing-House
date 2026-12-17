#pragma once
#include "Publication.h"

enum class CoverType { Soft, Hard };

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
    PrintBook(int id, std::string title, std::string genre, int year, int authorId,
              int pageCount, CoverType coverType, int printRun);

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
