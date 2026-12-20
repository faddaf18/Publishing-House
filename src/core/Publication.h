#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>

                                                            
class Publication {
private:
    int id_;
    std::string title_;
    std::string genre_;
    int year_;
    int authorId_;

protected:
    virtual void write(std::ostream& os) const = 0;
    virtual void read(std::istream& is) = 0;

public:
    Publication(int id, std::string title, std::string genre, int year, int authorId);
    virtual ~Publication() = default;

    int getId() const { return id_; }
    const std::string& getTitle() const { return title_; }
    const std::string& getGenre() const { return genre_; }
    int getYear() const { return year_; }
    int getAuthorId() const { return authorId_; }

    void setId(int id) { id_ = id; }
    void setAuthorId(int authorId) { authorId_ = authorId; }                                              
    void setTitle(std::string_view title);
    void setGenre(std::string_view genre);
    void setYear(int year);

    virtual double calculateCost() const = 0;                               
    virtual int productionDays() const = 0;                                   
    virtual std::string typeName() const = 0;                               

    friend bool operator==(const Publication& left, const Publication& right) { return left.id_ == right.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Publication& p) { return Publication::writeRecord(os, p); }
    friend std::istream& operator>>(std::istream& is, Publication& p) { return Publication::readRecord(is, p); }

private:
    static std::ostream& writeRecord(std::ostream& os, const Publication& p);
    static std::istream& readRecord(std::istream& is, Publication& p);
};

using PublicationPtr = std::shared_ptr<Publication>;
