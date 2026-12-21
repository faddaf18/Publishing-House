#pragma once
#include "core/headers/Publication.h"

enum class EBookFormat { PDF, EPUB, FB2 };

inline const char* toString(EBookFormat f) {
    using enum EBookFormat;
    switch (f) {
        case PDF:  return "PDF";
        case EPUB: return "EPUB";
        case FB2:  return "FB2";
    }
    return "?";
}

class EBook : public Publication {
    double fileSizeMb_;
    EBookFormat format_;
protected:
    void write(std::ostream& os) const override;
    void read(std::istream& is) override;
public:
    EBook(int id, std::string title, std::string genre, int year, int authorId,
          double fileSizeMb, EBookFormat format);

    double getFileSizeMb() const { return fileSizeMb_; }
    EBookFormat getFormat() const { return format_; }
    void setFormat(EBookFormat format) { format_ = format; }
    void setFileSizeMb(double fileSizeMb) { fileSizeMb_ = fileSizeMb; }

    double calculateCost() const override;
    int productionDays() const override;
    std::string typeName() const override { return "EBook"; }
};
